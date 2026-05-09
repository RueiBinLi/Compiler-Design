#ifndef __AST_FUNCTION_NODE_H
#define __AST_FUNCTION_NODE_H

#include "AST/ast.hpp"
#include "visitor/AstNodeVisitor.hpp"

#include <string>
#include <vector>

class FunctionNode : public AstNode {
  public:
    FunctionNode(const uint32_t line, const uint32_t col,
                 /* TODO: name, declarations, return type,
                  *       compound statement (optional) */
                 const char *const p_name,
                 std::vector<DeclNode*> *p_params,
                 const char *const p_return_type,
                 CompoundStatementNode* p_body);
    ~FunctionNode() = default;

    // void print() override;
    void accept(AstNodeVisitor &p_visitor) override { p_visitor.visit(*this); }
    void visitChildNodes(AstNodeVisitor &p_visitor) override;

    const char* getNameCString() const { return m_name.c_str(); }
    const char* getReturnTypeCString() const { return m_return_type.c_str(); }

    const char* getPrototypeCString() const { return m_prototype_string.c_str(); }

  private:
    // TODO: name, declarations, return type, compound statement
    std::string m_name;
    std::vector<DeclNode*> var_params;
    std::string m_return_type;
    CompoundStatementNode* m_body;
    std::string m_prototype_string;
};

#endif
