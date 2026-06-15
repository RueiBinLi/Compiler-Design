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
            "   addi, sp, sp, -4\n"
            "   sw t0, 0(sp)\n");
    }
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

    m_next_local_offset = -12;
    m_local_offsets.clear();

    auto visit_ast_node = [&](auto &ast_node) { ast_node->accept(*this); };
    m_in_global_scope = true;
    for_each(p_program.getDeclNodes().begin(), p_program.getDeclNodes().end(),
             visit_ast_node);
    m_in_global_scope = false;

    m_next_local_offset = -12;
    m_local_offsets.clear();
    for_each(p_program.getFuncNodes().begin(), p_program.getFuncNodes().end(),
             visit_ast_node);

    dumpInstructions(m_output_file.get(),
        ".section    .text\n"
        "    .align 2\n");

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

    if (m_in_global_scope) {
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

void CodeGenerator::visit(ConstantValueNode &p_constant_value) {}

void CodeGenerator::visit(FunctionNode &p_function) {
    // Reconstruct the scope for looking up the symbol entry.
    m_symbol_manager.pushScope(
        std::move(m_symbol_table_of_scoping_nodes.at(&p_function)));

    p_function.visitChildNodes(*this);

    // Remove the entries in the hash table
    m_symbol_manager.popScope();
}

void CodeGenerator::visit(CompoundStatementNode &p_compound_statement) {
    // Reconstruct the scope for looking up the symbol entry.
    m_symbol_manager.pushScope(
        std::move(m_symbol_table_of_scoping_nodes.at(&p_compound_statement)));

    p_compound_statement.visitChildNodes(*this);

    m_symbol_manager.popScope();
}

void CodeGenerator::visit(PrintNode &p_print) {}

void CodeGenerator::visit(BinaryOperatorNode &p_bin_op) {}

void CodeGenerator::visit(UnaryOperatorNode &p_un_op) {}

void CodeGenerator::visit(FunctionInvocationNode &p_func_invocation) {}

void CodeGenerator::visit(VariableReferenceNode &p_variable_ref) {}

void CodeGenerator::visit(AssignmentNode &p_assignment) {}

void CodeGenerator::visit(ReadNode &p_read) {}

void CodeGenerator::visit(IfNode &p_if) {}

void CodeGenerator::visit(WhileNode &p_while) {}

void CodeGenerator::visit(ForNode &p_for) {
    // Reconstruct the scope for looking up the symbol entry.
    m_symbol_manager.pushScope(
        std::move(m_symbol_table_of_scoping_nodes.at(&p_for)));

    p_for.visitChildNodes(*this);

    // Remove the entries in the hash table
    m_symbol_manager.popScope();
}

void CodeGenerator::visit(ReturnNode &p_return) {}
