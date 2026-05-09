#include "AST/CompoundStatement.hpp"
#include "AST/decl.hpp"

// TODO
CompoundStatementNode::CompoundStatementNode(const uint32_t line,
                                             const uint32_t col,
                                             std::vector<DeclNode*> *p_decls,
                                             std::vector<AstNode*> *p_statements)
    : AstNode{line, col} {
        if (p_decls != nullptr) {
            var_decls = std::move(*p_decls);
            delete p_decls;
        }

        if (p_statements != nullptr) {
            statements = std::move(*p_statements);
            delete p_statements;
        }
    }

// TODO: You may use code snippets in AstDumper.cpp
// void CompoundStatementNode::print() {}

void CompoundStatementNode::visitChildNodes(AstNodeVisitor &p_visitor) {
    // TODO
    for (auto &decl : var_decls) {
        if (decl != nullptr) {
            decl->accept(p_visitor);
        }
    }

    for (auto &statement : statements) {
        if (statement != nullptr) {
            statement->accept(p_visitor);
        }
    }
}
