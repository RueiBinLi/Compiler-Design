#ifndef __AST_VARIABLE_NODE_H
#define __AST_VARIABLE_NODE_H

#include "AST/ast.hpp"
#include "visitor/AstNodeVisitor.hpp"

#include <vector>
#include <string>

class ConstantValueNode;

class VariableNode : public AstNode {
  public:
    VariableNode(const uint32_t line, const uint32_t col,
                 /* TODO: variable name, type, constant value */
                 const char *const p_var_name,
                 const char *const p_type,
                 ConstantValueNode* p_const_value);
    ~VariableNode() = default;

    // void print() override;
    void accept(AstNodeVisitor &p_visitor) override { p_visitor.visit(*this); }
    void visitChildNodes(AstNodeVisitor &p_visitor) override;

    const char *getVarNameCString() const { return var_name.c_str(); }
    const char *getTypeCString() const { return type.c_str(); }

  private:
    // TODO: variable name, type, constant value
    std::string var_name;
    std::string type;
    ConstantValueNode* m_const_value;
};

#endif
