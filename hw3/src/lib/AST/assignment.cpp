#include "AST/assignment.hpp"

// TODO
AssignmentNode::AssignmentNode(const uint32_t line, const uint32_t col,
                               VariableReferenceNode* p_Lvalue,
                               AstNode* p_expr)
    : AstNode{line, col}, m_Lvalue(p_Lvalue), m_expr(p_expr) {}

// TODO: You may use code snippets in AstDumper.cpp
// void AssignmentNode::print() {}

void AssignmentNode::visitChildNodes(AstNodeVisitor &p_visitor) {
    // TODO
    if (m_Lvalue != nullptr) {
        m_Lvalue->accept(p_visitor);
    }

    if (m_expr != nullptr) {
        m_expr->accept(p_visitor);
    }
}
