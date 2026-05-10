#include "AST/for.hpp"

// TODO
ForNode::ForNode(const uint32_t line, const uint32_t col,
                 DeclNode* p_decl,
                 AssignmentNode* p_init,
                 ConstantValueNode* p_cond,
                 CompoundStatementNode* p_body)
    : AstNode{line, col}, m_decl(p_decl), m_init(p_init), m_cond(p_cond), m_body(p_body) {}

// TODO: You may use code snippets in AstDumper.cpp
// void ForNode::print() {}

void ForNode::visitChildNodes(AstNodeVisitor &p_visitor) {
    // TODO
    if (m_decl != nullptr) {
        m_decl->accept(p_visitor);
    }

    if (m_init != nullptr) {
        m_init->accept(p_visitor);
    }

    if (m_cond != nullptr) {
        m_cond->accept(p_visitor);
    }

    if (m_body != nullptr) {
        m_body->accept(p_visitor);
    }
}
