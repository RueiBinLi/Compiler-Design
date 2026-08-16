#ifndef __AST_FUNCTION_INVOCATION_NODE_H
#define __AST_FUNCTION_INVOCATION_NODE_H

#include "AST/expression.hpp"
#include "visitor/AstNodeVisitor.hpp"

#include <vector>
#include <string>

class FunctionInvocationNode : public ExpressionNode {
  public:
    FunctionInvocationNode(const uint32_t line, const uint32_t col,
                           /* TODO: function name, expressions */
                           const char *const p_name,
                           std::vector<AstNode*> *p_arguments);
    ~FunctionInvocationNode() = default;

    // void print() override;
    void accept(AstNodeVisitor &p_visitor) override { p_visitor.visit(*this); }
    void visitChildNodes(AstNodeVisitor &p_visitor) override;

    const char *getNameCString() const { return m_name.c_str(); }

  private:
    // TODO: function name, expressions
    std::string m_name;
    std::vector<AstNode*> m_arguments;
};

#endif
