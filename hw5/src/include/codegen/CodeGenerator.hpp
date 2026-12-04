#ifndef CODEGEN_CODE_GENERATOR_H
#define CODEGEN_CODE_GENERATOR_H

#include "sema/SemanticAnalyzer.hpp"
#include "sema/SymbolTable.hpp"
#include "visitor/AstNodeVisitor.hpp"

#include <cstdint>
#include <cstdio>
#include <memory>
#include <string>
#include <unordered_map>

class CodeGenerator final : public AstNodeVisitor {
  private:
    SymbolManager m_symbol_manager;
    std::string m_source_file_path;
    std::unordered_map<SemanticAnalyzer::AstNodeAddr,
                             SymbolManager::Table>
        m_symbol_table_of_scoping_nodes;
    /// NOTE: `FILE` cannot be simply deleted by `delete`, so we need a custom deleter.
    std::unique_ptr<FILE, decltype(&fclose)> m_output_file{nullptr, &fclose};
    bool m_in_global_scope = false;
    int m_next_local_offset = -12;
    std::unordered_map<const SymbolEntry *, int> m_local_offsets;
    bool m_is_lhs = false;
    int m_label_count = 0;
    std::string m_current_function_end_label;

    // ---- Optimization (enabled with `-O`) ----
    // Assembly is first written into an in-memory buffer so that a peephole
    // pass can rewrite it before it reaches the output file.
    bool m_optimize = false;
    std::string m_output_file_path;
    char *m_asm_buffer = nullptr;
    size_t m_asm_buffer_size = 0;

    /// Evaluates `p_expr` at compile time if it only involves integer/boolean
    /// literals, named constants, and side-effect-free operators.
    bool tryFoldConstant(const ExpressionNode &p_expr, int32_t &p_value);
    /// Emits `li t0, value` + push, i.e. the folded form of an expression.
    void emitFoldedConstant(int32_t p_value);
    /// Writes the buffered assembly to disk, running the peephole pass first
    /// when optimization is enabled.
    void flushOutput();

  public:
    ~CodeGenerator() = default;
    CodeGenerator(const std::string &source_file_name,
                  const std::string &save_path,
                  std::unordered_map<SemanticAnalyzer::AstNodeAddr,
                                           SymbolManager::Table>
                      &&p_symbol_table_of_scoping_nodes,
                  bool p_optimize = false);

    void visit(ProgramNode &p_program) override;
    void visit(DeclNode &p_decl) override;
    void visit(VariableNode &p_variable) override;
    void visit(ConstantValueNode &p_constant_value) override;
    void visit(FunctionNode &p_function) override;
    void visit(CompoundStatementNode &p_compound_statement) override;
    void visit(PrintNode &p_print) override;
    void visit(BinaryOperatorNode &p_bin_op) override;
    void visit(UnaryOperatorNode &p_un_op) override;
    void visit(FunctionInvocationNode &p_func_invocation) override;
    void visit(VariableReferenceNode &p_variable_ref) override;
    void visit(AssignmentNode &p_assignment) override;
    void visit(ReadNode &p_read) override;
    void visit(IfNode &p_if) override;
    void visit(WhileNode &p_while) override;
    void visit(ForNode &p_for) override;
    void visit(ReturnNode &p_return) override;
    void emitArrayAddress(VariableReferenceNode &p_var_ref, const SymbolEntry *entry);
    void emitArrayBaseAddress(const SymbolEntry *entry, const char *name);
};

#endif
