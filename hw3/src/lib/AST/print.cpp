#include "AST/print.hpp"

// TODO
PrintNode::PrintNode(const uint32_t line, const uint32_t col, AstNode *p_target)
    : AstNode{line, col}, m_target(p_target) {}

// TODO: You may use code snippets in AstDumper.cpp
// void PrintNode::print() {}

void PrintNode::accept(AstNodeVisitor &p_visitor) {
    p_visitor.visit(*this);
}

void PrintNode::visitChildNodes(AstNodeVisitor &p_visitor) {
    // TODO
    if (m_target != nullptr) {
        m_target->accept(p_visitor);
    }
}
