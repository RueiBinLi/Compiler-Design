#ifndef __AST_IF_NODE_H
#define __AST_IF_NODE_H

#include "AST/ast.hpp"
#include "AST/CompoundStatement.hpp"
#include "AST/expression.hpp"
#include "visitor/AstNodeVisitor.hpp"

#include <vector>

class CompoundStatementNode;

class IfNode : public AstNode {
  public:
    IfNode(const uint32_t line, const uint32_t col
           /* TODO: expression, compound statement, compound statement */,
           AstNode* p_expr,
           CompoundStatementNode* p_body,
           CompoundStatementNode* p_body_else);
    ~IfNode() = default;

    // void print() override;
    void accept(AstNodeVisitor &p_visitor) override { p_visitor.visit(*this); }
    void visitChildNodes(AstNodeVisitor &p_visitor) override;

  private:
    // TODO: expression, compound statement, compound statement
    AstNode* m_expr;
    CompoundStatementNode* m_body;
    CompoundStatementNode* m_body_else;
};

#endif
