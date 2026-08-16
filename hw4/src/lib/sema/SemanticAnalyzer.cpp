#include "sema/Error.hpp"
#include "sema/SemanticAnalyzer.hpp"
#include "sema/SymbolTable.hpp"
#include "AST/function.hpp"
#include "visitor/AstNodeInclude.hpp"

#include <vector>

namespace {
    bool isScalar(PTypeSharedPtr type) {
        return type != nullptr && 
            type->getDimensions().empty() &&
            (type->getPrimitiveType() == PType::PrimitiveTypeEnum::kIntegerType ||
            type->getPrimitiveType() == PType::PrimitiveTypeEnum::kRealType ||
            type->getPrimitiveType() == PType::PrimitiveTypeEnum::kBoolType ||
            type->getPrimitiveType() == PType::PrimitiveTypeEnum::kStringType);
    }
    
    bool isIntegerType(PTypeSharedPtr type) {
        return type != nullptr && isScalar(type) &&
            type->getPrimitiveType() == PType::PrimitiveTypeEnum::kIntegerType;
    }

    bool isRealType(PTypeSharedPtr type) {
        return type != nullptr && isScalar(type) &&
            type->getPrimitiveType() == PType::PrimitiveTypeEnum::kRealType;
    }

    bool isNumericType(PTypeSharedPtr type) {
        return type != nullptr && isScalar(type) &&
            (type->getPrimitiveType() == PType::PrimitiveTypeEnum::kIntegerType ||
             type->getPrimitiveType() == PType::PrimitiveTypeEnum::kRealType);
    }

    bool isVoidType(PTypeSharedPtr type) {
        return type != nullptr &&
            type->getPrimitiveType() == PType::PrimitiveTypeEnum::kVoidType;
    }

    bool isBoolean(PTypeSharedPtr type) {
        return type != nullptr && isScalar(type) &&
            type->getPrimitiveType() == PType::PrimitiveTypeEnum::kBoolType;
    }

    bool isString(PTypeSharedPtr type) {
        return type != nullptr && isScalar(type) &&
            type->getPrimitiveType() == PType::PrimitiveTypeEnum::kStringType;
    }

    bool isArray(PTypeSharedPtr type) {
        return type != nullptr &&
            !type->getDimensions().empty();
    }

    bool isOpArithmetic(const BinaryOperatorNode &p_bin_op) {
        return p_bin_op.getOperator() == Operator::kPlusOp ||
            p_bin_op.getOperator() == Operator::kMinusOp ||
            p_bin_op.getOperator() == Operator::kMultiplyOp ||
            p_bin_op.getOperator() == Operator::kDivideOp;
    }

    bool isOpLogical(const BinaryOperatorNode &p_bin_op) {
        return p_bin_op.getOperator() == Operator::kAndOp||
            p_bin_op.getOperator() == Operator::kOrOp;
    }

    bool isOpRelational(const BinaryOperatorNode &p_bin_op) {
        return p_bin_op.getOperator() == Operator::kLessOp ||
            p_bin_op.getOperator() == Operator::kLessOrEqualOp ||
            p_bin_op.getOperator() == Operator::kGreaterOp ||
            p_bin_op.getOperator() == Operator::kGreaterOrEqualOp ||
            p_bin_op.getOperator() == Operator::kEqualOp ||
            p_bin_op.getOperator() == Operator::kNotEqualOp;
    }

    bool canPassArgument(PTypeSharedPtr arg_type, PTypeSharedPtr param_type) {
        if (arg_type == nullptr || param_type == nullptr) {
            return false;
        } else if (arg_type->getPrimitiveType() == param_type->getPrimitiveType() &&
            arg_type->getDimensions() == param_type->getDimensions()
        ) {
            return true;
        } else if (isIntegerType(arg_type) && isRealType(param_type)) {
            return true;
        }
        return false;
    }

    bool canReturn(PTypeSharedPtr expected_type, PTypeSharedPtr actual_type) {
        if (expected_type == nullptr || actual_type == nullptr) {
            return false;
        }

        if (expected_type->getPrimitiveType() == actual_type->getPrimitiveType() &&
            expected_type->getDimensions() == actual_type->getDimensions()
        ) {
            return true;
        }

        if (isRealType(expected_type) && isIntegerType(actual_type)) {
            return true;
        }

        return false;
    }
}

bool SemanticAnalyzer::tryDeclarationSymbol(
                                const AstNode &node,
                                const std::string &name,
                                SymbolKind kind,
                                PTypeSharedPtr type,
                                const std::string &attribute,
                                const std::vector<PTypeSharedPtr> &parameter_types
) {
    bool redeclared = false;
    
    if (m_symbol_manager.lookupLocal(name) != nullptr) {
        redeclared = true;
    } else if (m_symbol_manager.lookupLoopVar(name) != nullptr) {
        redeclared = true;
    }

    if (redeclared) {
        m_has_semantic_error = true;

        m_error_printer.print(
            SymbolRedeclarationError(
                node.getLocation(),
                name.c_str()
            )
        );
        return false;
    }

    SymbolEntry entry(
        name,
        kind,
        m_symbol_manager.currentLevel(),
        type,
        attribute,
        parameter_types
    );

    m_symbol_manager.addSymbol(entry);
    return true;
}

void SemanticAnalyzer::visit(ProgramNode &p_program) {
    /*
     * TODO:
     *
     * 1. Push a new symbol table if this node forms a scope.
     * 2. Insert the symbol into current symbol table if this node is related to
     *    declaration (ProgramNode, VariableNode, FunctionNode).
     * 3. Traverse child nodes of this node.
     * 4. Perform semantic analyses of this node.
     * 5. Pop the symbol table pushed at the 1st step.
     */
    m_symbol_manager.pushScope();

    auto void_type = std::make_shared<PType>(
        PType::PrimitiveTypeEnum::kVoidType
    );
    SymbolEntry program_entry(
        std::string(p_program.getNameCString()), 
        SymbolKind::program, 
        m_symbol_manager.currentLevel(),
        void_type,
        ""
    );
    m_symbol_manager.addSymbol(program_entry);

    auto old_return_type = m_current_function_return_type;
    m_current_function_return_type = void_type;

    p_program.visitChildNodes(*this);

    m_current_function_return_type = old_return_type;

    // semantic analyzer

    if (m_dump_symbol_table) {
        m_symbol_manager.currentScope().dump();
    }
    m_symbol_manager.popScope();
}

void SemanticAnalyzer::visit(DeclNode &p_decl) {
    p_decl.visitChildNodes(*this);
}

void SemanticAnalyzer::visit(VariableNode &p_variable) {
    /*
     * TODO:
     *
     * 1. Push a new symbol table if this node forms a scope.
     * 2. Insert the symbol into current symbol table if this node is related to
     *    declaration (ProgramNode, VariableNode, FunctionNode).
     * 3. Traverse child nodes of this node.
     * 4. Perform semantic analyses of this node.
     * 5. Pop the symbol table pushed at the 1st step.
     */
    auto type = p_variable.getTypePtr();
    std::string attribute = "";

    SymbolKind kind;
    if (m_in_function_parameter) {
        kind = SymbolKind::parameter;
    } else if (p_variable.isConstant()) {
        kind = SymbolKind::constant;
        attribute = p_variable.getConstantValue()->getConstantValueCString();
    } else {
        kind = SymbolKind::variable;
    }

    bool declared = tryDeclarationSymbol(
        p_variable,
        std::string(p_variable.getNameCString()),
        kind,
        type,
        attribute
    );

    if (!declared) return;

    if (isArray(type)) {
        for (auto dimension : type->getDimensions()) {
            if (dimension <= 0) {
                m_has_semantic_error = true;
                m_error_printer.print(
                    NonPositiveArrayDimensionError(
                        p_variable.getLocation(),
                        p_variable.getNameCString()
                    )
                );
                auto *entry = m_symbol_manager.lookupLocal(p_variable.getNameCString());
                if (entry != nullptr) entry->setHasError();
                return;
            }
        }
    }

    p_variable.visitChildNodes(*this);
}

void SemanticAnalyzer::visit(ConstantValueNode &p_constant_value) {
    /*
     * TODO:
     *
     * 1. Push a new symbol table if this node forms a scope.
     * 2. Insert the symbol into current symbol table if this node is related to
     *    declaration (ProgramNode, VariableNode, FunctionNode).
     * 3. Traverse child nodes of this node.
     * 4. Perform semantic analyses of this node.
     * 5. Pop the symbol table pushed at the 1st step.
     */
    auto type = p_constant_value.getTypeSharedPtr();
    p_constant_value.setInferredType(type);
}

std::string SemanticAnalyzer::buildFunctionAttribute(FunctionNode &p_function) {
    std::vector<std::string>  parameter_types;

    for (const auto &decl : p_function.getParameters()) {
        for (const auto &var : decl->getVariables()) {
            parameter_types.emplace_back(var->getTypePtr()->getPTypeCString());
        }
    }

    std::string result;
    for (size_t i = 0; i < parameter_types.size(); i++) {
        if (i != 0) {
            result += ", ";
        }
        result += parameter_types[i];
    }
    
    return result;
}

std::vector<PTypeSharedPtr> SemanticAnalyzer::buildFunctionParameterTypes(FunctionNode &p_function) {
    std::vector<PTypeSharedPtr> parameter_types;

    for (const auto &decl : p_function.getParameters()) {
        for (const auto &var : decl->getVariables()) {
            parameter_types.emplace_back(var->getTypePtr());
        }
    }

    return parameter_types;
}

void SemanticAnalyzer::visit(FunctionNode &p_function) {
    /*
     * TODO:
     *
     * 1. Push a new symbol table if this node forms a scope.
     * 2. Insert the symbol into current symbol table if this node is related to
     *    declaration (ProgramNode, VariableNode, FunctionNode).
     * 3. Traverse child nodes of this node.
     * 4. Perform semantic analyses of this node.
     * 5. Pop the symbol table pushed at the 1st step.
     */
    auto type = std::make_shared<PType>(*p_function.getReturnType());
    auto attribute = buildFunctionAttribute(p_function);
    auto parameter_types = buildFunctionParameterTypes(p_function);

    bool declared = tryDeclarationSymbol(
        p_function,
        std::string(p_function.getNameCString()),
        SymbolKind::function,
        type,
        attribute,
        parameter_types
    );

    m_symbol_manager.pushScope();

    m_in_function_parameter = true;
    for (const auto &param_decl : p_function.getParameters()) {
        param_decl->accept(*this);
    }
    m_in_function_parameter = false;

    if (p_function.getBody() != nullptr) {
        m_skip_next_compound_scope = true;
        auto old_return_type = m_current_function_return_type;
        m_current_function_return_type = std::make_shared<PType>(*p_function.getReturnType());

        p_function.getBody()->accept(*this);

        m_current_function_return_type = old_return_type;
    }

    // semantic analysis

    if (m_dump_symbol_table) {
        m_symbol_manager.currentScope().dump();
    }
    m_symbol_manager.popScope();
}

void SemanticAnalyzer::visit(CompoundStatementNode &p_compound_statement) {
    /*
     * TODO:
     *
     * 1. Push a new symbol table if this node forms a scope.
     * 2. Insert the symbol into current symbol table if this node is related to
     *    declaration (ProgramNode, VariableNode, FunctionNode).
     * 3. Traverse child nodes of this node.
     * 4. Perform semantic analyses of this node.
     * 5. Pop the symbol table pushed at the 1st step.
     */
    if (m_skip_next_compound_scope) {
        m_skip_next_compound_scope = false;
        p_compound_statement.visitChildNodes(*this);
        return;
    }

    m_symbol_manager.pushScope();
    
    p_compound_statement.visitChildNodes(*this);

    // semantic analysis

    if (m_dump_symbol_table) {
        m_symbol_manager.currentScope().dump();
    }
    m_symbol_manager.popScope();
}

void SemanticAnalyzer::visit(PrintNode &p_print) {
    /*
     * TODO:
     *
     * 1. Push a new symbol table if this node forms a scope.
     * 2. Insert the symbol into current symbol table if this node is related to
     *    declaration (ProgramNode, VariableNode, FunctionNode).
     * 3. Traverse child nodes of this node.
     * 4. Perform semantic analyses of this node.
     * 5. Pop the symbol table pushed at the 1st step.
     */
    p_print.visitChildNodes(*this);

    auto target_type = p_print.getTarget()->getInferredType();

    if (target_type == nullptr) return;

    if (!isScalar(target_type)) {
        m_has_semantic_error = true;
        m_error_printer.print(
            PrintOutNonScalarTypeError(
                p_print.getTarget()->getLocation()
            )
        );
    }
}

void SemanticAnalyzer::visit(BinaryOperatorNode &p_bin_op) {
    /*
     * TODO:
     *
     * 1. Push a new symbol table if this node forms a scope.
     * 2. Insert the symbol into current symbol table if this node is related to
     *    declaration (ProgramNode, VariableNode, FunctionNode).
     * 3. Traverse child nodes of this node.
     * 4. Perform semantic analyses of this node.
     * 5. Pop the symbol table pushed at the 1st step.
     */
    p_bin_op.visitChildNodes(*this);

    auto left_type = p_bin_op.getLeftOperand()->getInferredType();
    auto right_type = p_bin_op.getRightOperand()->getInferredType();
    PTypeSharedPtr result_type = nullptr;

    if (!left_type || !right_type) return;

    // result type
    if (isOpArithmetic(p_bin_op)) {
        if (p_bin_op.getOperator() == Operator::kPlusOp && 
            isString(left_type) && isString(right_type)) 
        {
            result_type = std::make_shared<PType>(
                PType::PrimitiveTypeEnum::kStringType
            );
        } else {
            if (!isNumericType(left_type) || !isNumericType(right_type)) {
                m_has_semantic_error = true;
                m_error_printer.print(
                    InvalidBinaryOperandError(
                        p_bin_op.getLocation(),
                        p_bin_op.getOperator(),
                        left_type.get(),
                        right_type.get()
                    )
                );
                return;
            } else if (isRealType(left_type) || isRealType(right_type)) {
                result_type = std::make_shared<PType>(
                    PType::PrimitiveTypeEnum::kRealType
                );
            } else {
                result_type = std::make_shared<PType>(
                    PType::PrimitiveTypeEnum::kIntegerType
                );
            }
        }
    } else if (p_bin_op.getOperator() == Operator::kModOp) {
        if (isIntegerType(left_type) && isIntegerType(right_type)) {
            result_type = std::make_shared<PType>(
                PType::PrimitiveTypeEnum::kIntegerType
            );
        } else {
            m_has_semantic_error = true;
            m_error_printer.print(
                InvalidBinaryOperandError(
                    p_bin_op.getLocation(),
                    p_bin_op.getOperator(),
                    left_type.get(),
                    right_type.get()
                )
            );
            return;
        }
    } else if (isOpLogical(p_bin_op)) {
        if (isBoolean(left_type) && isBoolean(right_type)) {
            result_type = std::make_shared<PType>(
                PType::PrimitiveTypeEnum::kBoolType
            );
        } else {
            m_has_semantic_error = true;
            m_error_printer.print(
                InvalidBinaryOperandError(
                    p_bin_op.getLocation(),
                    p_bin_op.getOperator(),
                    left_type.get(),
                    right_type.get()
                )
            );
            return;
        }
    } else if (isOpRelational(p_bin_op)) {
        if (isNumericType(left_type) && isNumericType(right_type)) {
            result_type = std::make_shared<PType>(
                PType::PrimitiveTypeEnum::kBoolType
            );
        } else {
            m_has_semantic_error = true;
            m_error_printer.print(
                InvalidBinaryOperandError(
                    p_bin_op.getLocation(),
                    p_bin_op.getOperator(),
                    left_type.get(),
                    right_type.get()
                )
            );
            return;
        }
    }

    if (result_type != nullptr) {
        p_bin_op.setInferredType(result_type);
    }
}

void SemanticAnalyzer::visit(UnaryOperatorNode &p_un_op) {
    /*
     * TODO:
     *
     * 1. Push a new symbol table if this node forms a scope.
     * 2. Insert the symbol into current symbol table if this node is related to
     *    declaration (ProgramNode, VariableNode, FunctionNode).
     * 3. Traverse child nodes of this node.
     * 4. Perform semantic analyses of this node.
     * 5. Pop the symbol table pushed at the 1st step.
     */
    p_un_op.visitChildNodes(*this);

    auto type = p_un_op.getOperand()->getInferredType();

    if (!type) return;

    if (p_un_op.getOperator() == Operator::kNegOp) {
        if (!isNumericType(type)) {
            m_has_semantic_error = true;
            m_error_printer.print(
                InvalidUnaryOperandError(
                    p_un_op.getLocation(),
                    p_un_op.getOperator(),
                    type.get()
                )
            );
            return;
        }
    } else if (p_un_op.getOperator() == Operator::kNotOp) {
        if (!isBoolean(type)) {
            m_has_semantic_error = true;
            m_error_printer.print(
                InvalidUnaryOperandError(
                    p_un_op.getLocation(),
                    p_un_op.getOperator(),
                    type.get()
                )
            );
            return;
        }
    }

    p_un_op.setInferredType(type);
}

void SemanticAnalyzer::visit(FunctionInvocationNode &p_func_invocation) {
    /*
     * TODO:
     *
     * 1. Push a new symbol table if this node forms a scope.
     * 2. Insert the symbol into current symbol table if this node is related to
     *    declaration (ProgramNode, VariableNode, FunctionNode).
     * 3. Traverse child nodes of this node.
     * 4. Perform semantic analyses of this node.
     * 5. Pop the symbol table pushed at the 1st step.
     */
    p_func_invocation.visitChildNodes(*this);

    std::string func_name = p_func_invocation.getNameCString();
    SymbolEntry *entry = m_symbol_manager.lookup(func_name);

    if (entry == nullptr) {
        m_has_semantic_error = true;
        m_error_printer.print(
            UndeclaredSymbolError(
                p_func_invocation.getLocation(),
                func_name.c_str()
            )
        );
        return;
    }

    if (entry->getKind() != SymbolKind::function) {
        m_has_semantic_error = true;
        m_error_printer.print(
            NonFunctionSymbolError(
                p_func_invocation.getLocation(),
                func_name.c_str()
            )
        );
        return;
    }
    

    const auto &args = p_func_invocation.getArguments();
    const auto &parameters = entry->getParameterTypes();

    if (args.size() != parameters.size()) {
        m_has_semantic_error = true;
        m_error_printer.print(
            ArgumentNumberMismatchError(
                p_func_invocation.getLocation(),
                func_name.c_str()
            )
        );
        return;
    }

    bool has_argument_error = false;

    for (size_t i = 0; i < args.size(); i++) {
        auto arg_type = args[i]->getInferredType();
        auto param_type = parameters[i];
        if (arg_type == nullptr) {
            has_argument_error = true;
            continue;
        }
        if (!canPassArgument(arg_type, param_type)) {
            m_has_semantic_error = true;
            has_argument_error = true;
            m_error_printer.print(
                IncompatibleArgumentTypeError(
                    args[i]->getLocation(),
                    param_type.get(),
                    arg_type.get()
                )
            );
        }
    }

    auto type = entry->getType();
    if (!has_argument_error) {
        p_func_invocation.setInferredType(type);
    }
}

void SemanticAnalyzer::visit(VariableReferenceNode &p_variable_ref) {
    /*
     * TODO:
     *
     * 1. Push a new symbol table if this node forms a scope.
     * 2. Insert the symbol into current symbol table if this node is related to
     *    declaration (ProgramNode, VariableNode, FunctionNode).
     * 3. Traverse child nodes of this node.
     * 4. Perform semantic analyses of this node.
     * 5. Pop the symbol table pushed at the 1st step.
     */
    p_variable_ref.visitChildNodes(*this);

    std::string name = p_variable_ref.getNameCString();
    SymbolEntry *entry = m_symbol_manager.lookup(name);

    if (entry == nullptr) {
        m_has_semantic_error = true;
        m_error_printer.print(
            UndeclaredSymbolError(
                p_variable_ref.getLocation(),
                name.c_str()
            )
        );
        return;
    }

    if (entry->getKind() != SymbolKind::parameter &&
        entry->getKind() != SymbolKind::variable &&
        entry->getKind() != SymbolKind::loop_var &&
        entry->getKind() != SymbolKind::constant
    ) {
        m_has_semantic_error = true;
        m_error_printer.print(
            NonVariableSymbolError(
                p_variable_ref.getLocation(),
                name.c_str()
            )
        );
        return;
    }

    if (entry->hasError()) return;

    // For array
    auto type = entry->getType();
    for (const auto &index : p_variable_ref.getIndices()) {
        auto index_type = index->getInferredType();
        if (index_type == nullptr) {
            return;
        }
        if (!isIntegerType(index_type)) {
            m_has_semantic_error = true;
            m_error_printer.print(
                NonIntegerArrayIndexError(
                    index->getLocation()
                )
            );
            return;
        }
    }

    auto dimension_count = type->getDimensions().size();
    auto index_count = p_variable_ref.getIndices().size();
    if (index_count > dimension_count) {
        m_has_semantic_error = true;
        m_error_printer.print(
            OverArraySubscriptError(
                p_variable_ref.getLocation(),
                p_variable_ref.getNameCString()
            )
        );
        return;
    }

    std::vector<uint64_t> remaining_dimensions;

    for (size_t i = index_count; i < dimension_count; i++) {
        remaining_dimensions.emplace_back(type->getDimensions()[i]);
    }

    auto result_type = std::make_shared<PType>(
        type->getPrimitiveType()
    );

    result_type->setDimensions(remaining_dimensions);

    p_variable_ref.setInferredType(result_type);
}

void SemanticAnalyzer::visit(AssignmentNode &p_assignment) {
    /*
     * TODO:
     *
     * 1. Push a new symbol table if this node forms a scope.
     * 2. Insert the symbol into current symbol table if this node is related to
     *    declaration (ProgramNode, VariableNode, FunctionNode).
     * 3. Traverse child nodes of this node.
     * 4. Perform semantic analyses of this node.
     * 5. Pop the symbol table pushed at the 1st step.
     */
    p_assignment.visitChildNodes(*this);

    const auto Lvalue = p_assignment.getLvalue();
    const auto Lvalue_type = Lvalue->getInferredType();
    if (Lvalue_type == nullptr) return;

    std::string name = Lvalue->getNameCString();
    SymbolEntry *entry = m_symbol_manager.lookup(name);
    if (entry == nullptr) return;
    SymbolKind entry_kind = entry->getKind();

    if (isArray(Lvalue_type)) {
        m_has_semantic_error = true;
        m_error_printer.print(
            AssignToArrayTypeError(
                Lvalue->getLocation()
            )
        );
        return;
    } else if (entry_kind == SymbolKind::constant) {
        m_has_semantic_error = true;
        m_error_printer.print(
            AssignToConstantError(
                Lvalue->getLocation(),
                Lvalue->getNameCString()
            )
        );
        return;
    } else if (entry_kind == SymbolKind::loop_var && !m_in_loop_var_initialization) {
        m_has_semantic_error = true;
        m_error_printer.print(
            AssignToLoopVarError(
                Lvalue->getLocation()
            )
        );
        return;
    }

    const auto expr = p_assignment.getExpr();
    const auto expr_type = expr->getInferredType();
    if (expr_type == nullptr) return;

    if (isArray(expr_type)) {
        m_has_semantic_error = true;
        m_error_printer.print(
            AssignByArrayTypeError(
                expr->getLocation()
            )
        );
        return;
    } else if (Lvalue_type->getPrimitiveType() != expr_type->getPrimitiveType()) {
        if (isRealType(Lvalue_type) && isIntegerType(expr_type)) {
            return;
        } else {
            m_has_semantic_error = true;
            m_error_printer.print(
                IncompatibleAssignmentError(
                    p_assignment.getLocation(),
                    Lvalue_type.get(),
                    expr_type.get()
                )
            );
        }
    }
}

void SemanticAnalyzer::visit(ReadNode &p_read) {
    /*
     * TODO:
     *
     * 1. Push a new symbol table if this node forms a scope.
     * 2. Insert the symbol into current symbol table if this node is related to
     *    declaration (ProgramNode, VariableNode, FunctionNode).
     * 3. Traverse child nodes of this node.
     * 4. Perform semantic analyses of this node.
     * 5. Pop the symbol table pushed at the 1st step.
     */
    p_read.visitChildNodes(*this);

    const auto target = p_read.getTarget();
    std::string name = target->getNameCString();
    SymbolEntry *entry = m_symbol_manager.lookup(name);

    if (entry == nullptr) return;

    auto target_type = target->getInferredType();
    if (target_type == nullptr) return;
    if (!isScalar(target_type)) {
        m_has_semantic_error = true;
        m_error_printer.print(
            ReadToNonScalarTypeError(
                target->getLocation()
            )
        );
        return;
    }
    
    SymbolKind target_kind = entry->getKind();
    if (target_kind == SymbolKind::constant || target_kind == SymbolKind::loop_var) {
        m_has_semantic_error = true;
        m_error_printer.print(
            ReadToConstantOrLoopVarError(
                target->getLocation()
            )
        );
    }
}

void SemanticAnalyzer::visit(IfNode &p_if) {
    /*
     * TODO:
     *
     * 1. Push a new symbol table if this node forms a scope.
     * 2. Insert the symbol into current symbol table if this node is related to
     *    declaration (ProgramNode, VariableNode, FunctionNode).
     * 3. Traverse child nodes of this node.
     * 4. Perform semantic analyses of this node.
     * 5. Pop the symbol table pushed at the 1st step.
     */
    p_if.visitChildNodes(*this);

    const auto condition = p_if.getCondition();
    const auto condition_type = condition->getInferredType();
    if (condition_type == nullptr) return;

    if (!isBoolean(condition_type)) {
        m_has_semantic_error = true;
        m_error_printer.print(
            NonBooleanConditionError(
                condition->getLocation()
            )
        );
        return;
    }
}

void SemanticAnalyzer::visit(WhileNode &p_while) {
    /*
     * TODO:
     *
     * 1. Push a new symbol table if this node forms a scope.
     * 2. Insert the symbol into current symbol table if this node is related to
     *    declaration (ProgramNode, VariableNode, FunctionNode).
     * 3. Traverse child nodes of this node.
     * 4. Perform semantic analyses of this node.
     * 5. Pop the symbol table pushed at the 1st step.
     */
    p_while.visitChildNodes(*this);

    const auto condition = p_while.getCondition();
    const auto condition_type = condition->getInferredType();
    if (condition_type == nullptr) return;

    if (!isBoolean(condition_type)) {
        m_has_semantic_error = true;
        m_error_printer.print(
            NonBooleanConditionError(
                condition->getLocation()
            )
        );
        return;
    }
}

void SemanticAnalyzer::visit(ForNode &p_for) {
    /*
     * TODO:
     *
     * 1. Push a new symbol table if this node forms a scope.
     * 2. Insert the symbol into current symbol table if this node is related to
     *    declaration (ProgramNode, VariableNode, FunctionNode).
     * 3. Traverse child nodes of this node.
     * 4. Perform semantic analyses of this node.
     * 5. Pop the symbol table pushed at the 1st step.
     */
    m_symbol_manager.pushScope();

    auto int_type = std::make_shared<PType>(
        PType::PrimitiveTypeEnum::kIntegerType
    );
    auto loop_var_local = p_for.getLoopVarDecl();
    auto loop_var_node = loop_var_local->getVariables()[0].get();
    tryDeclarationSymbol(
        *loop_var_node,
        std::string(p_for.getLoopVarNameCString()),
        SymbolKind::loop_var,
        int_type,
        ""
    );

    auto init_expr = p_for.getInitStmt()->getExpr();
    auto end_expr = p_for.getEndCondition();
    auto lower_bound = dynamic_cast<const ConstantValueNode*>(init_expr);
    auto upper_bound = dynamic_cast<const ConstantValueNode*>(end_expr);

    if (lower_bound != nullptr && upper_bound != nullptr) {
        auto lower_value = lower_bound->getIntegerValue();
        auto upper_value = upper_bound->getIntegerValue();

        if (lower_value >= upper_value) {
            m_has_semantic_error = true;
            m_error_printer.print(
                NonIncrementalLoopVariableError(
                    p_for.getLocation()
                )
            );
        }
    }
    
    // Visit each of part, otherwise loop_var_decl will be visited twice
    m_in_loop_var_initialization = true;
    p_for.getInitStmt()->accept(*this);
    m_in_loop_var_initialization = false;
    p_for.getEndCondition()->accept(*this);
    p_for.getBody()->accept(*this);

    if (m_dump_symbol_table) {
        m_symbol_manager.currentScope().dump();
    }
    m_symbol_manager.popScope();
}

void SemanticAnalyzer::visit(ReturnNode &p_return) {
    /*
     * TODO:
     *
     * 1. Push a new symbol table if this node forms a scope.
     * 2. Insert the symbol into current symbol table if this node is related to
     *    declaration (ProgramNode, VariableNode, FunctionNode).
     * 3. Traverse child nodes of this node.
     * 4. Perform semantic analyses of this node.
     * 5. Pop the symbol table pushed at the 1st step.
     */
    p_return.visitChildNodes(*this);

    auto expected_type = m_current_function_return_type;
    if (expected_type == nullptr) return;

    if (expected_type != nullptr && isVoidType(expected_type)) {
        m_has_semantic_error = true;
        m_error_printer.print(
            ReturnFromVoidError(
                p_return.getLocation()
            )
        );
        return;
    }

    auto return_value = p_return.getRetureValue();
    auto actual_type = return_value->getInferredType();
    if (actual_type == nullptr) return;


    if (!canReturn(expected_type, actual_type)) {
        m_has_semantic_error = true;
        m_error_printer.print(
            IncompatibleReturnTypeError(
                return_value->getLocation(),
                expected_type.get(),
                actual_type.get()
            )
        );
        return;
    }
}