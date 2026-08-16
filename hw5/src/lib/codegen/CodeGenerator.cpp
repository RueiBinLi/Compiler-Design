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
#include <cstdio>
#include <memory>
#include <string>
#include <unordered_map>
#include <utility>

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

    bool isArrayParameter(const SymbolEntry *entry) {
        return entry->getKind() == SymbolEntry::KindEnum::kParameterKind &&
            isArrayType(entry->getTypePtr());
    }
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
                                 &&p_symbol_table_of_scoping_nodes)
    : m_symbol_manager(false /* no dump */),
      m_source_file_path(source_file_name),
      m_symbol_table_of_scoping_nodes(std::move(p_symbol_table_of_scoping_nodes)) {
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
    m_output_file.reset(fopen(output_file_path.c_str(), "w"));
    assert(m_output_file.get() && "Failed to open output file");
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
                const char *value = p_variable.getConstantPtr()->getConstantValueCString();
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
                const char *value = p_variable.getConstantPtr()->getConstantValueCString();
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
                const char *value = p_variable.getConstantPtr()->getConstantValueCString();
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
    auto it = m_symbol_table_of_scoping_nodes.find(&p_compound_statement);

    if (it != m_symbol_table_of_scoping_nodes.end()) {
        m_symbol_manager.pushScope(std::move(it->second));
        p_compound_statement.visitChildNodes(*this);
        m_symbol_manager.popScope();
    } else {
        // Function body may already use the FunctionNode scope.
        // So no need to push another scope here.
        p_compound_statement.visitChildNodes(*this);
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
