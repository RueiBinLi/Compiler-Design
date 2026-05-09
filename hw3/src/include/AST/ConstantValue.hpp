#ifndef __AST_CONSTANT_VALUE_NODE_H
#define __AST_CONSTANT_VALUE_NODE_H

#include "AST/expression.hpp"
#include "visitor/AstNodeVisitor.hpp"

#include <string>

class ConstantValueNode : public ExpressionNode {
  public:
    ConstantValueNode(const uint32_t line, const uint32_t col,
                      /* TODO: constant value */
                      const char *const p_constant_value,
                      const char *const p_constant_type);
    ~ConstantValueNode() = default;

    // void print() override;
    void accept(AstNodeVisitor &p_visitor) override { p_visitor.visit(*this); }
    void visitChildNodes(AstNodeVisitor &p_visitor) override;

    const char *getConstValueCString() const { return m_constant_value.c_str(); }
    const char *getConstTypeCString() const { return m_constant_type.c_str(); }

  private:
    // TODO: constant value
    std::string m_constant_value;
    std::string m_constant_type;
};

#endif
