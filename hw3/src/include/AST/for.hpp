#ifndef __AST_FOR_NODE_H
#define __AST_FOR_NODE_H

#include "AST/ast.hpp"
#include "AST/decl.hpp"
#include "AST/assignment.hpp"
#include "AST/ConstantValue.hpp"
#include "AST/CompoundStatement.hpp"
#include "visitor/AstNodeVisitor.hpp"

class DeclNode;
class AssignmentNode;
class ConstantValueNode;
class CompoundStatementNode;

class ForNode : public AstNode {
  public:
    ForNode(const uint32_t line, const uint32_t col,
            /* TODO: declaration, assignment, expression,
             *       compound statement */
            DeclNode* p_decl,
            AssignmentNode* p_init,
            ConstantValueNode* p_cond,
            CompoundStatementNode* p_body);
    ~ForNode() = default;

    // void print() override;
    void accept(AstNodeVisitor &p_visitor) override { p_visitor.visit(*this); }
    void visitChildNodes(AstNodeVisitor &p_visitor) override;

  private:
    // TODO: declaration, assignment, expression, compound statement
    DeclNode* m_decl;
    AssignmentNode* m_init;
    ConstantValueNode* m_cond;
    CompoundStatementNode* m_body;
};

#endif
