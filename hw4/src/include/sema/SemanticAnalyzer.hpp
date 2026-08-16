#ifndef SEMA_SEMANTIC_ANALYZER_H
#define SEMA_SEMANTIC_ANALYZER_H

#include "sema/ErrorPrinter.hpp"
#include "sema/SymbolTable.hpp"
#include "visitor/AstNodeVisitor.hpp"

class SemanticAnalyzer final : public AstNodeVisitor {
  private:
    ErrorPrinter m_error_printer{stderr};
    // TODO: something like symbol manager (manage symbol tables)
    //       context manager, return type manager
    SymbolManager m_symbol_manager;
    bool m_skip_next_compound_scope = false;
    bool m_in_function_parameter = false;
    bool m_has_semantic_error = false;
    bool m_in_loop_var_initialization = false;
    PTypeSharedPtr m_current_function_return_type = nullptr;
    bool m_dump_symbol_table = true;

  public:
    ~SemanticAnalyzer() = default;
    SemanticAnalyzer() = default;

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

    std::string buildFunctionAttribute(FunctionNode &p_function);
    std::vector<PTypeSharedPtr> buildFunctionParameterTypes(FunctionNode &p_function);
    bool tryDeclarationSymbol(
        const AstNode &node,
        const std::string &name,
        SymbolKind kind,
        PTypeSharedPtr type,
        const std::string &attribute,
        const std::vector<PTypeSharedPtr> &parameter_types = {}
    );
    bool hasSemanticError() const { return m_has_semantic_error; }
    explicit SemanticAnalyzer(bool dump_symbol_table)
      : m_dump_symbol_table(dump_symbol_table) {}
};

#endif
