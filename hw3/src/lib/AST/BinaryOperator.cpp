#include "AST/BinaryOperator.hpp"

// TODO
BinaryOperatorNode::BinaryOperatorNode(const uint32_t line, const uint32_t col,
                                       const char *const p_operator,
                                       AstNode* p_left_operand,
                                       AstNode* p_right_operand)
    : ExpressionNode{line, col}, m_operator(p_operator), m_left_operand(p_left_operand), m_right_operand(p_right_operand) {}

// TODO: You may use code snippets in AstDumper.cpp
// void BinaryOperatorNode::print() {}

void BinaryOperatorNode::visitChildNodes(AstNodeVisitor &p_visitor) {
    // TODO
    if (m_left_operand != nullptr) {
        m_left_operand->accept(p_visitor);
    }

    if (m_right_operand != nullptr) {
        m_right_operand->accept(p_visitor);
    }
}
