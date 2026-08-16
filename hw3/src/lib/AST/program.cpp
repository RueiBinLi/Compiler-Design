#include "AST/program.hpp"
#include "visitor/AstNodeVisitor.hpp"
#include "AST/CompoundStatement.hpp"
#include "AST/decl.hpp"
#include "AST/function.hpp"

// TODO
ProgramNode::ProgramNode(const uint32_t line, const uint32_t col,
                         const char *const p_name,
                         const char *const p_return_type,
                         std::vector<DeclNode*> *p_decls,
                         std::vector<FunctionNode*> *p_functions,
                         CompoundStatementNode* p_body)
    : AstNode{line, col}, name(p_name), return_type(p_return_type), m_body(p_body) { // we can't use var_decls(*p_decls), var_functions(*p_functions) here, because they may be nullptr.
        if (p_decls != nullptr) { // check it is not a nullptr
            var_decls = std::move(*p_decls); // move it to new object instead of copying
            delete p_decls; // delete the old object
        }

        if (p_functions != nullptr) {
            var_functions = std::move(*p_functions);
            delete p_functions;
        }
    }

// visitor pattern version: const char *ProgramNode::getNameCString() const { return name.c_str(); }

// void ProgramNode::print() {
//     // TODO
//     // outputIndentationSpace();

//     std::printf("program <line: %u, col: %u> %s %s\n",
//                 location.line, location.col,
//                 name.c_str(), "void");

//     // TODO
//     // incrementIndentation();
//     // visitChildNodes();
//     // decrementIndentation();
// }

void ProgramNode::visitChildNodes(AstNodeVisitor &p_visitor) { // visitor pattern version
    /* TODO
     *
     * for (auto &decl : var_decls) {
     *     decl->accept(p_visitor);
     * }
     *
     * // functions
     *
     * body->accept(p_visitor);
     */

    for (auto &decl : var_decls) {
        if (decl != nullptr) {
            decl->accept(p_visitor);
        }
    }

    for (auto &function : var_functions) {
        if (function != nullptr) {
            function->accept(p_visitor);
        }
    }

    if (m_body != nullptr) {
        m_body->accept(p_visitor);
    }
}
