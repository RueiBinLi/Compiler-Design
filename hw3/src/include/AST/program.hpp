#ifndef AST_PROGRAM_NODE_H
#define AST_PROGRAM_NODE_H

#include "AST/ast.hpp"
#include "visitor/AstNodeVisitor.hpp"

#include <string>
#include <vector>

class DeclNode;
class FunctionNode;
class CompoundStatementNode;

class ProgramNode final : public AstNode {
  private:
    std::string name;
    // TODO: return type, declarations, functions, compound statement
    std::string return_type;
    std::vector<DeclNode*> var_decls;
    std::vector<FunctionNode*> var_functions;
    CompoundStatementNode* m_body;

  public:
    ~ProgramNode() = default;
    ProgramNode(const uint32_t line, const uint32_t col,
                const char *const p_name,
                /* TODO: return type, declarations, functions,
                 *       compound statement */
                const char *const p_return_type,
                std::vector<DeclNode*> *p_decls,
                std::vector<FunctionNode*> *p_functions,
                CompoundStatementNode *p_body);

    // visitor pattern version: const char *getNameCString() const;
    const char *getNameCString() const { return name.c_str(); } // .c_str() is used to convert C++ sting to C language strng
    const char *getReturnTypeCString() const { return return_type.c_str(); }

    // void print() override;
    void accept(AstNodeVisitor &p_visitor) override { p_visitor.visit(*this); };
    void visitChildNodes(AstNodeVisitor &p_visitor) override;
};

#endif
