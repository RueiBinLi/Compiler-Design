#include "AST/ConstantValue.hpp"

// TODO
ConstantValueNode::ConstantValueNode(const uint32_t line, const uint32_t col,
                                     const char *const p_constant_value,
                                     const char *const p_constant_type)
    : ExpressionNode{line, col}, m_constant_value(p_constant_value), m_constant_type(p_constant_type) {}

// TODO: You may use code snippets in AstDumper.cpp
// void ConstantValueNode::print() {}

void ConstantValueNode::visitChildNodes(AstNodeVisitor &p_visitor) {

}