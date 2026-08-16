#include "AST/VariableReference.hpp"

// TODO
VariableReferenceNode::VariableReferenceNode(const uint32_t line,
                                             const uint32_t col,
                                             const char *const p_name,
                                             std::vector<AstNode*> *p_indices)
    : ExpressionNode{line, col}, m_name(p_name) {
        if (p_indices != nullptr) {
            m_indices = std::move(*p_indices);
            delete p_indices;
        }
    }

// TODO
// VariableReferenceNode::VariableReferenceNode(const uint32_t line,
//                                              const uint32_t col)
//     : ExpressionNode{line, col} {}

// TODO: You may use code snippets in AstDumper.cpp
// void VariableReferenceNode::print() {}

void VariableReferenceNode::visitChildNodes(AstNodeVisitor &p_visitor) {
    // TODO
    for (auto &indice : m_indices) {
        indice->accept(p_visitor);
    }
}
