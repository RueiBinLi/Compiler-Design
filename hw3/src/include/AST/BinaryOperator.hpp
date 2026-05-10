#ifndef __AST_BINARY_OPERATOR_NODE_H
#define __AST_BINARY_OPERATOR_NODE_H

#include "AST/expression.hpp"
#include "visitor/AstNodeVisitor.hpp"

#include <memory>
#include <string>

class BinaryOperatorNode : public ExpressionNode {
  public:
    BinaryOperatorNode(const uint32_t line, const uint32_t col
                       /* TODO: operator, expressions */,
                       const char *const p_operator,
                       AstNode* p_left_operand,
                       AstNode* p_right_operand);
    ~BinaryOperatorNode() = default;

    // void print() override;
    void accept(AstNodeVisitor &p_visitor) override { p_visitor.visit(*this); }
    void visitChildNodes(AstNodeVisitor &p_visitor) override;

    const char *getOperatorCString() const { return m_operator.c_str(); }

  private:
    // TODO: operator, expressions
    std::string m_operator;
    AstNode* m_left_operand;
    AstNode* m_right_operand;
};

#endif
