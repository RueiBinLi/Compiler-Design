#ifndef __AST_PRINT_NODE_H
#define __AST_PRINT_NODE_H

#include "AST/ast.hpp"
#include "visitor/AstNodeVisitor.hpp"

class PrintNode : public AstNode {
  public:
    PrintNode(const uint32_t line, const uint32_t col,
              /* TODO: expression */
              AstNode *p_target);
    ~PrintNode() = default;

    // void print() override; // based on virtual ~AstNode() = 0

    void accept(AstNodeVisitor &p_visitor) override;
    void visitChildNodes(AstNodeVisitor &p_visitor) override;

  private:
    // TODO: expression
    AstNode *m_target;
};

#endif
