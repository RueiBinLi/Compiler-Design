#include "AST/return.hpp"

// TODO
ReturnNode::ReturnNode(const uint32_t line, const uint32_t col,
                       AstNode* p_expr)
    : AstNode{line, col}, m_expr(p_expr) {}

// TODO: You may use code snippets in AstDumper.cpp
// void ReturnNode::print() {}

void ReturnNode::visitChildNodes(AstNodeVisitor &p_visitor) {
    // TODO
    if (m_expr != nullptr) {
        m_expr->accept(p_visitor);
    }
}
