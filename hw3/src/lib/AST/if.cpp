#include "AST/if.hpp"

#include <vector>

// TODO
IfNode::IfNode(const uint32_t line, const uint32_t col,
               AstNode* p_expr,
               CompoundStatementNode* p_body,
               CompoundStatementNode* p_body_else)
    : AstNode{line, col}, m_expr(p_expr), m_body(p_body), m_body_else(p_body_else) {}

// TODO: You may use code snippets in AstDumper.cpp
// void IfNode::print() {}

void IfNode::visitChildNodes(AstNodeVisitor &p_visitor) {
    // TODO
    if (m_expr != nullptr) {
        m_expr->accept(p_visitor);
    }

    if (m_body != nullptr) {
        m_body->accept(p_visitor);
    }

    if (m_body_else != nullptr) {
        m_body_else->accept(p_visitor);
    }
}
