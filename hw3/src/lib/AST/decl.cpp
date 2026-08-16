#include "AST/decl.hpp"
#include "visitor/AstNodeVisitor.hpp"
#include "AST/variable.hpp"

// TODO
DeclNode::DeclNode(const uint32_t line, const uint32_t col,
                   std::vector<VariableNode*> *p_variables)
    : AstNode{line, col} {
        if (p_variables != nullptr) {
            var_node = std::move(*p_variables);
            delete p_variables;
        }
    }

// TODO
//DeclNode::DeclNode(const uint32_t line, const uint32_t col)
//    : AstNode{line, col} {}

// TODO: You may use code snippets in AstDumper.cpp
// void DeclNode::print() {}

void DeclNode::visitChildNodes(AstNodeVisitor &p_visitor) {
    // TODO
    for (auto &var : var_node) {
        if (var != nullptr) {
            var->accept(p_visitor);
        }
    }
}
