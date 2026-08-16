#ifndef AST_EXPRESSION_NODE_H
#define AST_EXPRESSION_NODE_H

#include "AST/ast.hpp"
#include "AST/PType.hpp"

class SemanticAnalyzer;

class ExpressionNode : public AstNode {
  public:
    ~ExpressionNode() = default;
    ExpressionNode(const uint32_t line, const uint32_t col)
        : AstNode{line, col} {}

    PTypeSharedPtr m_inferred_type;
    bool m_has_semantic_error = false;

  protected:
    // for carrying type of result of an expression
    // TODO: for next assignment
    friend class SemanticAnalyzer;

    void setInferredType(PTypeSharedPtr type) {
      m_inferred_type = type;
    }

    PTypeSharedPtr getInferredType() const {
      return m_inferred_type;
    }

    void setSemanticError() {
      m_has_semantic_error = true;
    }

    bool getSemanticError() const {
      return m_has_semantic_error;
    }
 };

#endif
