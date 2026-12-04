#include "AST/CompoundStatement.hpp"
#include "AST/for.hpp"
#include "AST/function.hpp"
#include "AST/program.hpp"
#include "codegen/CodeGenerator.hpp"
#include "sema/SemanticAnalyzer.hpp"
#include "sema/SymbolTable.hpp"
#include "visitor/AstNodeInclude.hpp"

#include <algorithm>
#include <cassert>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <memory>
#include <sstream>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace {
    static void dumpInstructions(FILE *p_out_file, const char *format, ...) {
        va_list args;
        va_start(args, format);
        vfprintf(p_out_file, format, args);
        va_end(args);
    }

    static void emitFunctionHeader(FILE *p_out_file, const char *name) {
        dumpInstructions(p_out_file, 
            "   .globl %s\n"
            "   .type %s, @function\n"
            "%s:\n", name, name, name);
    }

    static void emitFunctionPrologue(FILE *p_out_file) {
        dumpInstructions(p_out_file,
            "   addi sp, sp, -128\n"
            "   sw ra, 124(sp)\n"
            "   sw s0, 120(sp)\n"
            "   addi s0, sp, 128\n");
    }

    static void emitFunctionEpilogue(FILE *p_out_file, const char *name) {
        dumpInstructions(p_out_file,
            "   lw ra, 124(sp)\n"
            "   lw s0, 120(sp)\n"
            "   addi sp, sp, 128\n"
            "   jr ra\n"
            "   .size %s, .-%s\n", name, name);
    }

    static void emitPush(FILE *p_out_file) {
        dumpInstructions(p_out_file,
            "   addi sp, sp, -4\n"
            "   sw t0, 0(sp)\n");
    }

    static void emitPop(FILE *p_out_file, const char *name) {
        dumpInstructions(p_out_file,
            "   lw %s, 0(sp)\n"
            "   addi sp, sp, 4\n",
            name);
    }

    static void emitBinaryOperator(FILE *p_out_file, const char *op) {
        dumpInstructions(p_out_file,
            "   %s t0, t1, t0\n",
            op);
    }

    // Push 0 or 1 by operator, so that the conditional statement can use this to jump
    static void emitRelationalOperator(FILE *p_out_file, const char *op, const char *left, const char *right, int label) {
        dumpInstructions(p_out_file,
            "   li t2, 0\n"
            "   %s %s, %s, L_true_%d\n"
            "   j L_end_%d\n"
            "L_true_%d:\n"
            "   li t2, 1\n"
            "L_end_%d:\n"
            "   mv t0, t2\n",
            op, left, right, label, label, label, label);
    }

    bool isArrayType(const PType *type) {
        return type && !type->getDimensions().empty();
    }

    int getArrayElementCount(const PType *type) {
        int count = 1;
        for (auto dim : type->getDimensions()) {
            count *= static_cast<int>(dim);
        }
        return count;
    }

    int getArrayBytes(const PType *type) {
        return getArrayElementCount(type) * 4;
    }

    int getStride(const std::vector<uint64_t> &dims, int index_pos) {
        int stride = 1;
        for (int i = index_pos + 1; i < static_cast<int>(dims.size()); i++) {
            stride *= static_cast<int>(dims[i]);
        }
        return stride;
    }

    /// Booleans are stored as 0/1; other literals are emitted verbatim.
    std::string constantAsImmediate(const char *p_value) {
        const std::string value = p_value;
        if (value == "true") return "1";
        if (value == "false") return "0";
        return value;
    }

    bool isArrayParameter(const SymbolEntry *entry) {
        return entry->getKind() == SymbolEntry::KindEnum::kParameterKind &&
            isArrayType(entry->getTypePtr());
    }

    // ======================================================================
    // Optimization helpers
    // ======================================================================

    /// Converts an integer or boolean literal to a 32-bit value.
    /// Reals, strings, and integers that do not fit in 32 bits are rejected.
    bool constantToInt32(const Constant *p_constant, int32_t &p_value) {
        if (p_constant == nullptr) {
            return false;
        }
        const PType *type = p_constant->getTypePtr();
        if (type == nullptr || !type->getDimensions().empty()) {
            return false;
        }
        if (type->isPrimitiveInteger()) {
            const int64_t value = p_constant->integer();
            if (value < std::numeric_limits<int32_t>::min() ||
                value > std::numeric_limits<int32_t>::max()) {
                return false;
            }
            p_value = static_cast<int32_t>(value);
            return true;
        }
        if (type->isPrimitiveBool()) {
            p_value = std::string(p_constant->getConstantValueCString()) == "true";
            return true;
        }
        return false;
    }

    /// 32-bit two's-complement wrap-around, matching RISC-V `add`/`sub`/`mul`.
    int32_t wrapToInt32(int64_t p_value) {
        return static_cast<int32_t>(static_cast<uint32_t>(p_value));
    }

    /// Returns k if p_value == 2^k (k >= 1), otherwise -1.
    int log2IfPowerOfTwo(int32_t p_value) {
        if (p_value <= 1 || (p_value & (p_value - 1)) != 0) {
            return -1;
        }
        int k = 0;
        while ((1 << k) != p_value) {
            ++k;
        }
        return k;
    }

    // ----------------------------------------------------------------------
    // Peephole optimizer for the stack-machine assembly
    // ----------------------------------------------------------------------

    std::string trim(const std::string &p_line) {
        const auto begin = p_line.find_first_not_of(" \t");
        if (begin == std::string::npos) {
            return "";
        }
        const auto end = p_line.find_last_not_of(" \t");
        return p_line.substr(begin, end - begin + 1);
    }

    bool isPush(const std::vector<std::string> &p_lines, size_t i) {
        return i + 1 < p_lines.size() &&
               trim(p_lines[i]) == "addi sp, sp, -4" &&
               trim(p_lines[i + 1]) == "sw t0, 0(sp)";
    }

    /// Matches `lw R, 0(sp)` + `addi sp, sp, 4` and returns R.
    bool isPop(const std::vector<std::string> &p_lines, size_t i,
               std::string &p_reg) {
        if (i + 1 >= p_lines.size() || trim(p_lines[i + 1]) != "addi sp, sp, 4") {
            return false;
        }
        const std::string line = trim(p_lines[i]);
        const std::string prefix = "lw ";
        const std::string suffix = ", 0(sp)";
        if (line.compare(0, prefix.size(), prefix) != 0 ||
            line.size() <= prefix.size() + suffix.size() ||
            line.compare(line.size() - suffix.size(), suffix.size(), suffix) != 0) {
            return false;
        }
        p_reg = line.substr(prefix.size(),
                            line.size() - prefix.size() - suffix.size());
        return true;
    }

    std::vector<std::string> splitOperands(const std::string &p_line,
                                           std::string &p_opcode) {
        std::vector<std::string> operands;
        const auto space = p_line.find(' ');
        p_opcode = p_line.substr(0, space);
        if (space == std::string::npos) {
            return operands;
        }
        std::stringstream rest(p_line.substr(space + 1));
        std::string operand;
        while (std::getline(rest, operand, ',')) {
            operands.push_back(trim(operand));
        }
        return operands;
    }

    /// True for a simple instruction that only writes t0 and reads neither
    /// `p_reg` nor sp: `li t0, C`, `la t0, sym`, `lw t0, off(base)`,
    /// `addi t0, src, imm`. Such an instruction can be moved past a
    /// `mv p_reg, t0` without changing the program's meaning.
    bool onlyWritesT0(const std::string &p_line, const std::string &p_reg) {
        std::string opcode;
        const auto ops = splitOperands(trim(p_line), opcode);
        if (ops.size() < 2 || ops[0] != "t0") {
            return false;
        }
        auto reads = [&](const std::string &operand) {
            return operand.find(p_reg) != std::string::npos ||
                   operand.find("sp") != std::string::npos;
        };
        if (opcode == "li" || opcode == "la") {
            return ops.size() == 2;
        }
        if (opcode == "lw") {
            return ops.size() == 2 && !reads(ops[1]);
        }
        if (opcode == "addi") {
            return ops.size() == 3 && !reads(ops[1]);
        }
        return false;
    }

    /// Repeatedly applies local rewrites until nothing changes:
    ///   1. push t0; pop R             ->  mv R, t0       (nothing if R == t0)
    ///   2. push t0; X; pop R          ->  mv R, t0; X    (X only writes t0)
    ///   3. j L; L:                    ->  L:
    ///   4. mv R, R                    ->  (removed)
    std::vector<std::string> runPeephole(std::vector<std::string> p_lines) {
        bool changed = true;
        while (changed) {
            changed = false;
            std::vector<std::string> out;
            out.reserve(p_lines.size());
            for (size_t i = 0; i < p_lines.size(); ++i) {
                std::string reg;
                if (isPush(p_lines, i)) {
                    if (isPop(p_lines, i + 2, reg)) {
                        if (reg != "t0") {
                            out.push_back("   mv " + reg + ", t0");
                        }
                        i += 3;
                        changed = true;
                        continue;
                    }
                    // Allow one or two t0-only instructions between the pair.
                    bool matched = false;
                    for (size_t gap = 1; gap <= 2 && !matched; ++gap) {
                        if (!isPop(p_lines, i + 2 + gap, reg) || reg == "t0") {
                            continue;
                        }
                        bool movable = true;
                        for (size_t k = 0; k < gap; ++k) {
                            movable = movable &&
                                      onlyWritesT0(p_lines[i + 2 + k], reg);
                        }
                        if (!movable) {
                            continue;
                        }
                        out.push_back("   mv " + reg + ", t0");
                        for (size_t k = 0; k < gap; ++k) {
                            out.push_back(p_lines[i + 2 + k]);
                        }
                        i += 2 + gap + 1;
                        matched = true;
                    }
                    if (matched) {
                        changed = true;
                        continue;
                    }
                }

                const std::string line = trim(p_lines[i]);
                if (line.compare(0, 2, "j ") == 0 && i + 1 < p_lines.size() &&
                    trim(p_lines[i + 1]) == line.substr(2) + ":") {
                    changed = true;
                    continue;
                }
                std::string opcode;
                const auto ops = splitOperands(line, opcode);
                if (opcode == "mv" && ops.size() == 2 && ops[0] == ops[1]) {
                    changed = true;
                    continue;
                }
                out.push_back(p_lines[i]);
            }
            p_lines.swap(out);
        }
        return p_lines;
    }
}

bool CodeGenerator::tryFoldConstant(const ExpressionNode &p_expr,
                                    int32_t &p_value) {
    if (auto constant = dynamic_cast<const ConstantValueNode *>(&p_expr)) {
        return constantToInt32(constant->getConstantPtr(), p_value);
    }

    if (auto ref = dynamic_cast<const VariableReferenceNode *>(&p_expr)) {
        // Constant propagation: `var n: 10;` makes every `n` a literal 10.
        if (!ref->getIndices().empty()) {
            return false;
        }
        const SymbolEntry *entry = m_symbol_manager.lookup(ref->getNameCString());
        if (entry == nullptr ||
            entry->getKind() != SymbolEntry::KindEnum::kConstantKind) {
            return false;
        }
        return constantToInt32(entry->getAttribute().constant(), p_value);
    }

    if (auto un_op = dynamic_cast<const UnaryOperatorNode *>(&p_expr)) {
        int32_t operand;
        if (!tryFoldConstant(un_op->getOperand(), operand)) {
            return false;
        }
        switch (un_op->getOp()) {
        case Operator::kNegOp:
            p_value = wrapToInt32(-static_cast<int64_t>(operand));
            return true;
        case Operator::kNotOp:
            p_value = operand == 0;
            return true;
        default:
            return false;
        }
    }

    if (auto bin_op = dynamic_cast<const BinaryOperatorNode *>(&p_expr)) {
        int32_t lhs, rhs;
        if (!tryFoldConstant(bin_op->getLeftOperand(), lhs) ||
            !tryFoldConstant(bin_op->getRightOperand(), rhs)) {
            return false;
        }
        const int64_t l = lhs, r = rhs;
        switch (bin_op->getOp()) {
        case Operator::kPlusOp: p_value = wrapToInt32(l + r); return true;
        case Operator::kMinusOp: p_value = wrapToInt32(l - r); return true;
        case Operator::kMultiplyOp: p_value = wrapToInt32(l * r); return true;
        case Operator::kDivideOp:
        case Operator::kModOp:
            // Leave run-time traps/overflow to the hardware semantics.
            if (rhs == 0 ||
                (lhs == std::numeric_limits<int32_t>::min() && rhs == -1)) {
                return false;
            }
            p_value = bin_op->getOp() == Operator::kDivideOp ? lhs / rhs
                                                              : lhs % rhs;
            return true;
        case Operator::kLessOp: p_value = lhs < rhs; return true;
        case Operator::kLessOrEqualOp: p_value = lhs <= rhs; return true;
        case Operator::kGreaterOp: p_value = lhs > rhs; return true;
        case Operator::kGreaterOrEqualOp: p_value = lhs >= rhs; return true;
        case Operator::kEqualOp: p_value = lhs == rhs; return true;
        case Operator::kNotEqualOp: p_value = lhs != rhs; return true;
        default:
            return false;
        }
    }

    return false;
}

void CodeGenerator::emitFoldedConstant(int32_t p_value) {
    dumpInstructions(m_output_file.get(), "   li t0, %d\n", p_value);
    emitPush(m_output_file.get());
}

void CodeGenerator::flushOutput() {
    // Closing the memory stream finalizes m_asm_buffer / m_asm_buffer_size.
    m_output_file.reset();
    std::string assembly(m_asm_buffer ? m_asm_buffer : "", m_asm_buffer_size);
    free(m_asm_buffer);
    m_asm_buffer = nullptr;

    if (m_optimize) {
        std::vector<std::string> lines;
        std::stringstream stream(assembly);
        std::string line;
        while (std::getline(stream, line)) {
            lines.push_back(line);
        }
        assembly.clear();
        for (const auto &optimized : runPeephole(std::move(lines))) {
            assembly += optimized;
            assembly += '\n';
        }
    }

    FILE *out = fopen(m_output_file_path.c_str(), "w");
    assert(out && "Failed to open output file");
    fputs(assembly.c_str(), out);
    fclose(out);
}

void CodeGenerator::emitArrayBaseAddress(const SymbolEntry *entry, const char *name) {
    if (entry->getLevel() == 0) {
        dumpInstructions(m_output_file.get(),
            "   la t0, %s\n",
            name);
    } else {
        int offset = m_local_offsets[entry];

        if (isArrayParameter(entry)) {
            dumpInstructions(m_output_file.get(),
                "   lw t0, %d(s0)\n",
                offset);
        } else {
            dumpInstructions(m_output_file.get(),
                "   addi t0, s0, %d\n",
                offset);
        }
    }
}

void CodeGenerator::emitArrayAddress(VariableReferenceNode &p_var_ref, const SymbolEntry *entry) {
    const PType *type = entry->getTypePtr();
    const auto &dims = type->getDimensions();
    const auto &indices = p_var_ref.getIndices();

    dumpInstructions(m_output_file.get(),
        "   li t0, 0\n");
    emitPush(m_output_file.get());

    bool old = m_is_lhs;
    m_is_lhs = false;

    for (int i = 0; i < static_cast<int>(indices.size()); i++) {
        indices[i]->accept(*this);

        emitPop(m_output_file.get(), "t0");

        int stride = getStride(dims, i);

        if (stride != 1) {
            dumpInstructions(m_output_file.get(),
                "   li t1, %d\n"
                "   mul t0, t0, t1\n",
                stride);
        }

        emitPop(m_output_file.get(), "t1");

        dumpInstructions(m_output_file.get(),
            "   add t0, t1, t0\n");

        emitPush(m_output_file.get());
    }

    m_is_lhs = old;

    emitArrayBaseAddress(entry, p_var_ref.getNameCString());

    emitPop(m_output_file.get(), "t1");

    dumpInstructions(m_output_file.get(),
        "   slli t1, t1, 2\n"
        "   add t0, t0, t1\n");
}

CodeGenerator::CodeGenerator(const std::string &source_file_name,
                             const std::string &save_path,
                             std::unordered_map<SemanticAnalyzer::AstNodeAddr,
                                                      SymbolManager::Table>
                                 &&p_symbol_table_of_scoping_nodes,
                             bool p_optimize)
    : m_symbol_manager(false /* no dump */),
      m_source_file_path(source_file_name),
      m_symbol_table_of_scoping_nodes(std::move(p_symbol_table_of_scoping_nodes)),
      m_optimize(p_optimize) {
    // FIXME: assume that the source file is always xxxx.p
    const auto &real_path =
        save_path.empty() ? std::string{"."} : save_path;
    auto slash_pos = source_file_name.rfind('/');
    auto dot_pos = source_file_name.rfind('.');

    if (slash_pos != std::string::npos) {
        ++slash_pos;
    } else {
        slash_pos = 0;
    }
    auto output_file_path{
        real_path + "/" +
        source_file_name.substr(slash_pos, dot_pos - slash_pos) + ".S"};
    m_output_file_path = output_file_path;
    // Buffer the assembly in memory; flushOutput() writes it to disk.
    m_output_file.reset(open_memstream(&m_asm_buffer, &m_asm_buffer_size));
    assert(m_output_file.get() && "Failed to open output buffer");
}

void CodeGenerator::visit(ProgramNode &p_program) {
    // Generate RISC-V instructions for program header
    // clang-format off
    constexpr const char *const riscv_assembly_file_prologue =
        "    .file \"%s\"\n"
        "    .option nopic\n";
    // clang-format on
    dumpInstructions(m_output_file.get(), riscv_assembly_file_prologue,
                     m_source_file_path.c_str());

    // Reconstruct the scope for looking up the symbol entry.
    // Hint: Use m_symbol_manager->lookup(symbol_name) to get the symbol entry.
    m_symbol_manager.pushScope(
        std::move(m_symbol_table_of_scoping_nodes.at(&p_program)));

    auto visit_ast_node = [&](auto &ast_node) { ast_node->accept(*this); };
    m_in_global_scope = true;
    for_each(p_program.getDeclNodes().begin(), p_program.getDeclNodes().end(),
             visit_ast_node);
    m_in_global_scope = false;

    dumpInstructions(m_output_file.get(),
        ".section    .text\n"
        "    .align 2\n");

    m_next_local_offset = -12;
    m_local_offsets.clear();
    for_each(p_program.getFuncNodes().begin(), p_program.getFuncNodes().end(),
             visit_ast_node);

    m_next_local_offset = -12;
    m_local_offsets.clear();
    emitFunctionHeader(m_output_file.get(), "main");
    emitFunctionPrologue(m_output_file.get());

    const_cast<CompoundStatementNode &>(p_program.getBody()).accept(*this);

    emitFunctionEpilogue(m_output_file.get(), "main");

    m_symbol_manager.popScope();

    flushOutput();
}

void CodeGenerator::visit(DeclNode &p_decl) {
    p_decl.visitChildNodes(*this);
}

void CodeGenerator::visit(VariableNode &p_variable) {
    auto entry = m_symbol_manager.lookup(
        p_variable.getNameCString()
    );
    if (entry == nullptr) return;

    const char *name = p_variable.getNameCString();
    const PType *type = entry->getTypePtr();

    if (m_in_global_scope) {
        if (isArrayType(type)) {
            int total_bytes = getArrayBytes(type);

            if (entry->getKind() == SymbolEntry::KindEnum::kVariableKind) {
                dumpInstructions(m_output_file.get(),
                    ".comm %s, %d, 4\n", name, total_bytes);
            } else if (entry->getKind() == SymbolEntry::KindEnum::kConstantKind) {
                const std::string value_str = constantAsImmediate(p_variable.getConstantPtr()->getConstantValueCString());
                const char *value = value_str.c_str();
                dumpInstructions(m_output_file.get(),
                    ".section   .rodata\n"
                    "   .align 2\n"
                    "   .globl %s\n"
                    "   .type %s, @object\n"
                    "%s:\n"
                    "   .word %s\n",
                    name, name, name, value);
            }
        } else {
            if (entry->getKind() == SymbolEntry::KindEnum::kVariableKind) {
                dumpInstructions(m_output_file.get(),
                    ".comm %s, 4, 4\n", name);
            } else if (entry->getKind() == SymbolEntry::KindEnum::kConstantKind) {
                const std::string value_str = constantAsImmediate(p_variable.getConstantPtr()->getConstantValueCString());
                const char *value = value_str.c_str();
                dumpInstructions(m_output_file.get(),
                    ".section   .rodata\n"
                    "   .align 2\n"
                    "   .globl %s\n"
                    "   .type %s, @object\n"
                    "%s:\n"
                    "   .word %s\n",
                    name, name, name, value);
            }
        } 
    } else {
        if (isArrayType(type)) {
            int total_bytes = getArrayBytes(type);
            
            int base_offset = m_next_local_offset - total_bytes + 4;
            m_local_offsets[entry] = base_offset;
            m_next_local_offset -= total_bytes;
        } else {
            int offset = m_next_local_offset;
            m_local_offsets[entry] = offset;
            m_next_local_offset -= 4;

            if (entry->getKind() == SymbolEntry::KindEnum::kConstantKind) {
                const std::string value_str = constantAsImmediate(p_variable.getConstantPtr()->getConstantValueCString());
                const char *value = value_str.c_str();
                dumpInstructions(m_output_file.get(),
                    "   li t0, %s\n"
                    "   sw t0, %d(s0)\n",
                    value, offset);
            }
        }
    }
}

void CodeGenerator::visit(ConstantValueNode &p_constant_value) {
    std::string value = p_constant_value.getConstantValueCString();

    if (value == "true") {
        value = "1";
    } else if (value == "false") {
        value = "0";
    }

    dumpInstructions(m_output_file.get(),
        "   li t0, %s\n",
        value.c_str());
    
    emitPush(m_output_file.get());
}

void CodeGenerator::visit(FunctionNode &p_function) {
    // Reconstruct the scope for looking up the symbol entry.
    m_symbol_manager.pushScope(
        std::move(m_symbol_table_of_scoping_nodes.at(&p_function)));

    m_next_local_offset = -12;
    m_local_offsets.clear();

    const char *name = p_function.getNameCString();
    const auto &parameters = p_function.getParameters();
    auto parameters_num = p_function.getParametersNum(parameters);
    m_current_function_end_label = std::string("L_func_end_") + name;

    emitFunctionHeader(m_output_file.get(), name);
    emitFunctionPrologue(m_output_file.get());

    int i = 0;
    for (const auto &param_decl : parameters) {
        for (const auto &param_var : param_decl->getVariables()) {
            auto entry = m_symbol_manager.lookup(
                param_var->getNameCString()
            );
            // if (entry == nullptr) return;
            if (entry == nullptr) {
                fprintf(stderr, "[codegen] cannot find parameter: %s in function %s\n",
                        param_var->getNameCString(),
                        p_function.getNameCString());
                continue;
            }

            int offset = m_next_local_offset;
            m_local_offsets[entry] = m_next_local_offset;
            m_next_local_offset -= 4;

            if (i <= 7) {
                std::string reg = "a" + std::to_string(i);

                dumpInstructions(m_output_file.get(),
                    "   sw %s, %d(s0)\n",
                    reg.c_str(), offset);
            } else {
                int caller_stack_offset = 4 * (parameters_num - 1 - i);
                dumpInstructions(m_output_file.get(),
                    "   lw t0, %d(s0)\n"
                    "   sw t0, %d(s0)\n",
                    caller_stack_offset, offset);
            }
            ++i;
        }
    }

    p_function.getBody().accept(*this);

    dumpInstructions(m_output_file.get(),
        "%s:\n",
        m_current_function_end_label.c_str());
    emitFunctionEpilogue(m_output_file.get(), name);

    // Remove the entries in the hash table
    m_symbol_manager.popScope();
}

void CodeGenerator::visit(CompoundStatementNode &p_compound_statement) {
    auto visit_children = [&]() {
        if (!m_optimize) {
            p_compound_statement.visitChildNodes(*this);
            return;
        }
        for (const auto &decl : p_compound_statement.getDeclNodes()) {
            decl->accept(*this);
        }
        for (const auto &stmt : p_compound_statement.getStmtNodes()) {
            stmt->accept(*this);
            // Dead-code elimination: nothing after `return` can execute.
            if (dynamic_cast<ReturnNode *>(stmt.get()) != nullptr) {
                break;
            }
        }
    };

    auto it = m_symbol_table_of_scoping_nodes.find(&p_compound_statement);

    if (it != m_symbol_table_of_scoping_nodes.end()) {
        m_symbol_manager.pushScope(std::move(it->second));
        visit_children();
        m_symbol_manager.popScope();
    } else {
        // Function body may already use the FunctionNode scope.
        // So no need to push another scope here.
        visit_children();
    }
    // Reconstruct the scope for looking up the symbol entry.
    // m_symbol_manager.pushScope(
    //     std::move(m_symbol_table_of_scoping_nodes.at(&p_compound_statement)));

    // p_compound_statement.visitChildNodes(*this);

    // m_symbol_manager.popScope();
}

void CodeGenerator::visit(PrintNode &p_print) {

    bool old = m_is_lhs;

    auto &expr = p_print.getTarget();
    m_is_lhs = false;
    expr.accept(*this);

    m_is_lhs = old;

    emitPop(m_output_file.get(), "a0");
    dumpInstructions(m_output_file.get(),
        "   jal ra, printInt\n");
}

void CodeGenerator::visit(BinaryOperatorNode &p_bin_op) {
    bool old = m_is_lhs;
    m_is_lhs = false;
    ExpressionNode &left_operand = p_bin_op.getLeftOperand();
    ExpressionNode &right_operand = p_bin_op.getRightOperand();
    std::string op = p_bin_op.getOpCString();

    if (m_optimize) {
        int32_t folded;
        // Constant folding: evaluate the whole subtree at compile time.
        if (tryFoldConstant(p_bin_op, folded)) {
            emitFoldedConstant(folded);
            m_is_lhs = old;
            return;
        }

        int32_t lhs_value = 0, rhs_value = 0;
        const bool lhs_const = tryFoldConstant(left_operand, lhs_value);
        const bool rhs_const = tryFoldConstant(right_operand, rhs_value);

        // Algebraic simplification: x+0, 0+x, x-0, x*1, 1*x, x/1 -> x.
        ExpressionNode *only = nullptr;
        if (op == "+" && rhs_const && rhs_value == 0) only = &left_operand;
        else if (op == "+" && lhs_const && lhs_value == 0) only = &right_operand;
        else if (op == "-" && rhs_const && rhs_value == 0) only = &left_operand;
        else if (op == "*" && rhs_const && rhs_value == 1) only = &left_operand;
        else if (op == "*" && lhs_const && lhs_value == 1) only = &right_operand;
        else if (op == "/" && rhs_const && rhs_value == 1) only = &left_operand;
        if (only != nullptr) {
            only->accept(*this);
            m_is_lhs = old;
            return;
        }

        // Strength reduction: x * 2^k -> x << k.
        if (op == "*") {
            int shift = -1;
            ExpressionNode *other = nullptr;
            if (rhs_const && (shift = log2IfPowerOfTwo(rhs_value)) > 0) {
                other = &left_operand;
            } else if (lhs_const && (shift = log2IfPowerOfTwo(lhs_value)) > 0) {
                other = &right_operand;
            }
            if (other != nullptr) {
                other->accept(*this);
                emitPop(m_output_file.get(), "t0");
                dumpInstructions(m_output_file.get(),
                    "   slli t0, t0, %d\n", shift);
                emitPush(m_output_file.get());
                m_is_lhs = old;
                return;
            }
        }
    }
    left_operand.accept(*this);
    right_operand.accept(*this);

    emitPop(m_output_file.get(), "t0");
    emitPop(m_output_file.get(), "t1");

    int label = m_label_count++;

    if (op == "+") {
        emitBinaryOperator(m_output_file.get(), "add");
    } else if (op == "-") {
        emitBinaryOperator(m_output_file.get(), "sub");
    } else if (op == "*") {
        emitBinaryOperator(m_output_file.get(), "mul");
    } else if (op == "/") {
        emitBinaryOperator(m_output_file.get(), "div");
    } else if (op == "mod") {
        emitBinaryOperator(m_output_file.get(), "rem");
    } else if (op == "<") {
        emitRelationalOperator(m_output_file.get(), "blt", "t1", "t0", label);
    } else if (op == "<=") {
        emitRelationalOperator(m_output_file.get(), "bge", "t0", "t1", label);
    } else if (op == ">") {
        emitRelationalOperator(m_output_file.get(), "blt", "t0", "t1", label);
    } else if (op == ">=") {
        emitRelationalOperator(m_output_file.get(), "bge", "t1", "t0", label);
    } else if (op == "=") {
        emitRelationalOperator(m_output_file.get(), "beq", "t1", "t0", label);
    } else if (op == "<>") {
        emitRelationalOperator(m_output_file.get(), "bne", "t1", "t0", label);
    } 

    emitPush(m_output_file.get());

    m_is_lhs = old;
}

void CodeGenerator::visit(UnaryOperatorNode &p_un_op) {
    bool old = m_is_lhs;
    m_is_lhs = false;

    std::string op = p_un_op.getOpCString();
    ExpressionNode &operand = p_un_op.getOperand();

    int32_t folded;
    if (m_optimize && tryFoldConstant(p_un_op, folded)) {
        emitFoldedConstant(folded);
        m_is_lhs = old;
        return;
    }

    operand.accept(*this);

    m_is_lhs = old;

    if (op == "neg") {
        emitPop(m_output_file.get(), "t0");
        dumpInstructions(m_output_file.get(),
            "   sub t0, zero, t0\n");
        emitPush(m_output_file.get());
    } else if (op == "not") {
        int label = m_label_count++;

        emitPop(m_output_file.get(), "t0");
        dumpInstructions(m_output_file.get(),
            "   li t1, 0\n"
            "   beq t0, zero, L_not_true_%d\n"
            "   j L_not_end_%d\n"
            "L_not_true_%d:\n"
            "   li t1, 1\n"
            "L_not_end_%d:\n"
            "   mv t0, t1\n",
            label, label, label, label);
        emitPush(m_output_file.get());
    }
}

void CodeGenerator::visit(FunctionInvocationNode &p_func_invocation) {
    const auto &Arguments = p_func_invocation.getArguments();
    for (const auto &Arg : Arguments) {
        Arg->accept(*this);
    }

    int Arguments_num = Arguments.size();
    int reg_arg_count = std::min(Arguments_num,8);
    
    for (int i = 0; i < reg_arg_count; i++) {
        int stack_offset = 4 * (Arguments_num - 1 - i);
        dumpInstructions(m_output_file.get(),
            "   lw a%d, %d(sp)\n",
            i, stack_offset);
    }

    dumpInstructions(m_output_file.get(),
        "   jal ra, %s\n",
        p_func_invocation.getNameCString());

    if (Arguments_num > 0) {
        dumpInstructions(m_output_file.get(),
            "   addi sp, sp, %d\n",
            Arguments_num * 4);
    }

    dumpInstructions(m_output_file.get(),
        "   mv t0, a0\n");
    emitPush(m_output_file.get());
}

void CodeGenerator::visit(VariableReferenceNode &p_variable_ref) {
    auto entry = m_symbol_manager.lookup(
        p_variable_ref.getNameCString()
    );
    if (entry == nullptr) return;
    const PType *type = entry->getTypePtr();

    bool isArray = isArrayType(type);
    const auto &indices = p_variable_ref.getIndices();

    const char *name = entry->getNameCString();

    // Constant propagation: read a named scalar constant as an immediate.
    int32_t folded;
    if (m_optimize && !m_is_lhs && tryFoldConstant(p_variable_ref, folded)) {
        emitFoldedConstant(folded);
        return;
    }

    auto it = m_local_offsets.find(entry);
    
    if (!isArray) {
        if (it != m_local_offsets.end()) {
        int offset = it->second; 
        if (m_is_lhs) { // Address
            dumpInstructions(m_output_file.get(),
                "   addi t0, s0, %d\n",
                offset);
            emitPush(m_output_file.get());
        } else { // value
            dumpInstructions(m_output_file.get(),
                "   lw t0, %d(s0)\n",
                offset);
            emitPush(m_output_file.get());
        }
        } else {
            if (m_is_lhs) {
                dumpInstructions(m_output_file.get(),
                    "   la t0, %s\n",
                    name);
                emitPush(m_output_file.get());
            } else {
                dumpInstructions(m_output_file.get(),
                    "   la t0, %s\n"
                    "   lw t0, 0(t0)\n",
                    name);
                emitPush(m_output_file.get());
            }
        }
        return;
    }

    if (isArray && indices.empty() && !m_is_lhs) {
        emitArrayBaseAddress(entry, name);
        emitPush(m_output_file.get());
        return;
    }

    emitArrayAddress(p_variable_ref, entry);

    bool full_indexed = indices.size() == type->getDimensions().size();

    if (m_is_lhs) {
        emitPush(m_output_file.get());
    } else {
        if (full_indexed) {
            dumpInstructions(m_output_file.get(),
                "   lw t0, 0(t0)\n");
            emitPush(m_output_file.get());
        } else {
            emitPush(m_output_file.get());
        }
    }
}

void CodeGenerator::visit(AssignmentNode &p_assignment) {
    auto &Lvalue = p_assignment.getLvalue();
    auto &expr = p_assignment.getExpr();

    bool old = m_is_lhs;

    m_is_lhs = true;
    Lvalue.accept(*this);
    
    m_is_lhs = false;
    expr.accept(*this);

    m_is_lhs = old;
    
    emitPop(m_output_file.get(), "t0");
    emitPop(m_output_file.get(), "t1");
    dumpInstructions(m_output_file.get(),
        "   sw t0, 0(t1)\n");
}

void CodeGenerator::visit(ReadNode &p_read) {
    bool old = m_is_lhs;

    auto &expr = p_read.getTarget();
    m_is_lhs = true;
    expr.accept(*this);

    m_is_lhs = old;

    dumpInstructions(m_output_file.get(),
        "   jal ra, readInt\n");
    emitPop(m_output_file.get(), "t0");
    dumpInstructions(m_output_file.get(),
        "   sw a0, 0(t0)\n");
}

void CodeGenerator::visit(IfNode &p_if) {
    bool old = m_is_lhs;

    auto &condition = p_if.getCondition();

    // Dead-code elimination: a constant condition keeps only one branch.
    int32_t folded;
    if (m_optimize && tryFoldConstant(condition, folded)) {
        if (folded != 0) {
            p_if.getBody().accept(*this);
        } else if (p_if.hasElseBody()) {
            p_if.getElseBody().accept(*this);
        }
        return;
    }

    m_is_lhs = false;
    condition.accept(*this);

    m_is_lhs = old;

    int label = m_label_count++;

    emitPop(m_output_file.get(), "t0");

    if (p_if.hasElseBody()) {
        dumpInstructions(m_output_file.get(),
            "   beq t0, zero, L_else_%d\n"
            "L_if_%d:\n",
            label, label);
        
        auto &body = p_if.getBody();
        body.accept(*this);

        dumpInstructions(m_output_file.get(),
            "   j L_if_end_%d\n"
            "L_else_%d:\n",
            label, label);
        
        auto &else_body = p_if.getElseBody();
        else_body.accept(*this);
    } else {
        dumpInstructions(m_output_file.get(),
            "   beq t0, zero, L_if_end_%d\n"
            "L_if_%d:\n",
            label, label);
        
        auto &body = p_if.getBody();
        body.accept(*this);
    }

    dumpInstructions(m_output_file.get(),
        "L_if_end_%d:\n",
        label);    
}

void CodeGenerator::visit(WhileNode &p_while) {
    // Dead-code elimination: `while false` never runs its body.
    int32_t folded;
    if (m_optimize && tryFoldConstant(p_while.getCondition(), folded) &&
        folded == 0) {
        return;
    }

    int label = m_label_count++;
    
    dumpInstructions(m_output_file.get(),
        "L_while_begin_%d:\n",
        label);
   
    bool old = m_is_lhs;

    auto &condition = p_while.getCondition();
    m_is_lhs = false;
    condition.accept(*this);

    m_is_lhs = old;

    emitPop(m_output_file.get(), "t0");
    dumpInstructions(m_output_file.get(),
        "   beq t0, zero, L_while_end_%d\n",
        label);

    auto &body = p_while.getBody();
    body.accept(*this);

    dumpInstructions(m_output_file.get(),
        "   j L_while_begin_%d\n"
        "L_while_end_%d:\n",
        label, label);
}

void CodeGenerator::visit(ForNode &p_for) {
    // Reconstruct the scope for looking up the symbol entry.
    m_symbol_manager.pushScope(
        std::move(m_symbol_table_of_scoping_nodes.at(&p_for)));
    
    auto entry = m_symbol_manager.lookup(
        p_for.getInitStmt().getLvalue().getNameCString()
    );
    if (entry == nullptr) {
        m_symbol_manager.popScope();
        return;
    }

    int offset = m_next_local_offset;
    m_local_offsets[entry] = offset;
    m_next_local_offset -= 4;

    p_for.getInitStmt().accept(*this);

    int label = m_label_count++;
    dumpInstructions(m_output_file.get(),
        "L_for_condition_%d:\n",
        label);

    dumpInstructions(m_output_file.get(),
        "   lw t0, %d(s0)\n",
        offset);
    emitPush(m_output_file.get());
    
    p_for.getEndCondition().accept(*this);
    emitPop(m_output_file.get(), "t0");
    emitPop(m_output_file.get(), "t1");

    dumpInstructions(m_output_file.get(),
        "   bge t1, t0, L_for_end_%d\n"
        "L_for_begin_%d:\n",
        label, label);

    p_for.getBody().accept(*this);

    dumpInstructions(m_output_file.get(),
        "   lw t0, %d(s0)\n"
        "   addi t0, t0, 1\n"
        "   sw t0, %d(s0)\n"
        "   j L_for_condition_%d\n"
        "L_for_end_%d:\n",
        offset, offset, label, label);
    
    // p_for.visitChildNodes(*this);

    // Remove the entries in the hash table
    m_symbol_manager.popScope();
}

void CodeGenerator::visit(ReturnNode &p_return) {
    p_return.visitChildNodes(*this);

    emitPop(m_output_file.get(), "t0");
    dumpInstructions(m_output_file.get(),
        "   mv a0, t0\n"
        "   j %s\n",
        m_current_function_end_label.c_str());
}
