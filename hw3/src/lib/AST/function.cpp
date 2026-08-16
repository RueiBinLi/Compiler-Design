#include "AST/function.hpp"
#include "AST/decl.hpp"
#include "AST/CompoundStatement.hpp"
#include "AST/variable.hpp"

// TODO
FunctionNode::FunctionNode(const uint32_t line, const uint32_t col,
                           const char *const p_name,
                           std::vector<DeclNode*> *p_params,
                           const char *const p_return_type,
                           CompoundStatementNode* p_body)
    : AstNode{line, col}, m_name(p_name), m_return_type(p_return_type), m_body(p_body) {
        if (p_params != nullptr) {
            var_params = std::move(*p_params);
            delete p_params;
        }

        bool is_first = true;
        
        m_prototype_string = "(";
        for (const auto *decl_node : var_params) {
            for (const auto *var_node : decl_node->getVariables()) {
                if (!is_first) {
                    m_prototype_string += ", ";
                }

                m_prototype_string += var_node->getTypeCString();
                is_first = false;
            }
        }
        m_prototype_string += ")";
    }

// TODO: You may use code snippets in AstDumper.cpp
// void FunctionNode::print() {}

void FunctionNode::visitChildNodes(AstNodeVisitor &p_visitor) {
    // TODO
    for (auto *param : var_params) {
        if (param != nullptr) {
            param->accept(p_visitor);
        }
    }

    if (m_body != nullptr) {
        m_body->accept(p_visitor);
    }
}
