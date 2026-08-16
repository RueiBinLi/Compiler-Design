#include "AST/UnaryOperator.hpp"

// TODO
UnaryOperatorNode::UnaryOperatorNode(const uint32_t line, const uint32_t col,
                                     const char *const p_operator,
                                     AstNode* p_operand)
    : ExpressionNode{line, col}, m_operator(p_operator), m_operand(p_operand) {}

// TODO: You may use code snippets in AstDumper.cpp
// void UnaryOperatorNode::print() {}

void UnaryOperatorNode::visitChildNodes(AstNodeVisitor &p_visitor) {
    // TODO
    if (m_operand != nullptr) {
        m_operand->accept(p_visitor);
    }
}
