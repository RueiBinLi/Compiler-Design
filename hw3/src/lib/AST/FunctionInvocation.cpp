#include "AST/FunctionInvocation.hpp"

// TODO
FunctionInvocationNode::FunctionInvocationNode(const uint32_t line,
                                               const uint32_t col,
                                               const char *const p_name,
                                               std::vector<AstNode*> *p_arguments)
    : ExpressionNode{line, col}, m_name(p_name) {
        if (p_arguments != nullptr) {
            m_arguments = std::move(*p_arguments);
            delete p_arguments;
        }
    }

// TODO: You may use code snippets in AstDumper.cpp
// void FunctionInvocationNode::print() {}

void FunctionInvocationNode::visitChildNodes(AstNodeVisitor &p_visitor) {
    // TODO
    for (auto &argument : m_arguments) {
        if (argument != nullptr) {
            argument->accept(p_visitor);
        }
    }
}
