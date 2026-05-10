#include "AST/while.hpp"

// TODO
WhileNode::WhileNode(const uint32_t line, const uint32_t col,
                     AstNode* p_expr,
                     CompoundStatementNode* p_body)
    : AstNode{line, col}, m_expr(p_expr), m_body(p_body) {}

// TODO: You may use code snippets in AstDumper.cpp
// void WhileNode::print() {}

void WhileNode::visitChildNodes(AstNodeVisitor &p_visitor) {
    // TODO
    if (m_expr != nullptr) {
        m_expr->accept(p_visitor);
    }

    if (m_body != nullptr) {
        m_body->accept(p_visitor);
    }
}
