%{
#include "AST/BinaryOperator.hpp"
#include "AST/CompoundStatement.hpp"
#include "AST/ConstantValue.hpp"
#include "AST/FunctionInvocation.hpp"
#include "AST/UnaryOperator.hpp"
#include "AST/VariableReference.hpp"
#include "AST/assignment.hpp"
#include "AST/ast.hpp"
#include "AST/decl.hpp"
#include "AST/expression.hpp"
#include "AST/for.hpp"
#include "AST/function.hpp"
#include "AST/if.hpp"
#include "AST/print.hpp"
#include "AST/program.hpp"
#include "AST/read.hpp"
#include "AST/return.hpp"
#include "AST/variable.hpp"
#include "AST/while.hpp"
#include "AST/AstDumper.hpp"

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#define YYLTYPE yyltype

typedef struct YYLTYPE {
    uint32_t first_line;
    uint32_t first_column;
    uint32_t last_line;
    uint32_t last_column;
} yyltype;

extern uint32_t line_num;   /* declared in scanner.l */
extern char current_line[]; /* declared in scanner.l */
extern FILE *yyin;          /* declared by lex */
extern char *yytext;        /* declared by lex */

static AstNode *root;

extern "C" int yylex(void);
static void yyerror(const char *msg);
extern int yylex_destroy(void);
%}

// This guarantees that headers do not conflict when included together.
%define api.token.prefix {TOK_}

%code requires {
    #include <vector>
    #include <string>

    class AstNode;
    class DeclNode;
    class FunctionNode;
    class CompoundStatementNode;
    class VariableNode;
    class ConstantValueNode;
    class BinaryOperatorNode;
    class UnaryOperatorNode;
    class FunctionInvocationNode;
    class VariableReferenceNode;
    class AssignmentNode;
    class ReadNode;
    class IfNode;
    class WhileNode;
    class ForNode;
    class ReturnNode;

    struct IDInfo {
        char *id;
        uint32_t line;
        uint32_t col;
    };
}

    /* For yylval */
%union {
    /* basic semantic value */
    char *identifier;

    AstNode *node;
    std::vector<AstNode*> *node_list;
    std::vector<DeclNode*> *decl_list_ptr;
    std::vector<FunctionNode*> *function_list_ptr;
    CompoundStatementNode *compound_stmt_ptr;

    std::vector<IDInfo> *id_list_ptr;
    DeclNode *decl_ptr;
    char *type_ptr;
    
    char *neg_or_not_ptr;
    ConstantValueNode *literal_const_ptr;

    FunctionNode *function_ptr;
    std::vector<AstNode*> *stmt_list_ptr;

    FunctionInvocationNode *function_invocation_ptr;

    VariableReferenceNode *var_ref_ptr;
    std::vector<VariableReferenceNode*> *var_ref_list_ptr;

    IfNode *if_ptr;
    WhileNode *while_ptr;
    ForNode *for_ptr;
    ReturnNode *return_ptr;
};

%type <node> ProgramUnit Statement Simple Expression
%type <identifier> ProgramName ID FunctionName
%type <decl_list_ptr> DeclarationList Declarations FormalArgs FormalArgList
%type <function_list_ptr> FunctionList Functions
%type <compound_stmt_ptr> CompoundStatement ElseOrNot

%type <id_list_ptr> IdList
%type <decl_ptr> Declaration FormalArg
%type <type_ptr> Type ScalarType ArrType ArrDecl ReturnType

%type <neg_or_not_ptr> NegOrNot
%type <literal_const_ptr> LiteralConstant StringAndBoolean IntegerAndReal

%type <function_ptr> FunctionDeclaration FunctionDefinition Function

%type <stmt_list_ptr> StatementList Statements

%type <node_list> ExpressionList Expressions ArrRefs ArrRefList  
%type <function_invocation_ptr> FunctionCall FunctionInvocation

%type <var_ref_ptr> VariableReference

%type <if_ptr> Condition
%type <while_ptr> While
%type <for_ptr> For
%type <return_ptr> Return

    /* Follow the order in scanner.l */

    /* Delimiter */
%token COMMA SEMICOLON COLON
%token L_PARENTHESIS R_PARENTHESIS
%token L_BRACKET R_BRACKET

    /* Operator */
%token ASSIGN
    /* TODO: specify the precedence of the following operators */
%token MULTIPLY DIVIDE MOD
%token LESS LESS_OR_EQUAL EQUAL GREATER GREATER_OR_EQUAL NOT_EQUAL
%token OR AND NOT
%token PLUS MINUS

    /* Keyword */
%token ARRAY BOOLEAN INTEGER REAL STRING
%token END BEGIN
%token DO ELSE FOR IF THEN WHILE
%token DEF OF TO RETURN VAR
%token FALSE TRUE
%token PRINT READ

    /* Identifier */
%token ID

    /* Literal */
// %token INT_LITERAL
// %token REAL_LITERAL
// %token STRING_LITERAL
%token <identifier> INT_LITERAL REAL_LITERAL STRING_LITERAL

%left OR
%left AND
%right NOT
%left LESS LESS_OR_EQUAL EQUAL GREATER GREATER_OR_EQUAL NOT_EQUAL
%left PLUS MINUS
%left MULTIPLY DIVIDE MOD
%right UMINUS

%%

ProgramUnit:
    Program { /* do nothing */ }
    |
    Function { /* do nothing */ }

Program:
    ProgramName SEMICOLON
    /* ProgramBody */
    DeclarationList FunctionList CompoundStatement
    /* End of ProgramBody */
    END {
        root = new ProgramNode(@1.first_line, @1.first_column,
                               $1, "void", $3, $4, $5);

        free($1);
    }
;

ProgramName:
    ID {
        $$ = $1;
    }
;

DeclarationList:
    Epsilon {
        $$ = nullptr;
    }
    |
    Declarations {
        $$ = $1;
    }
;

Declarations:
    Declaration {
        $$ = new std::vector<DeclNode*>();
        $$->push_back($1);
    }
    |
    Declarations Declaration {
        $$ = $1;
        $$->push_back($2);
    }
;

FunctionList:
    Epsilon {
        $$ = nullptr;
    }
    |
    Functions {
        $$ = $1;
    }
;

Functions:
    Function {
        $$ = new std::vector<FunctionNode*>();
        $$->push_back($1);
    }
    |
    Functions Function {
        $$ = $1;
        $$->push_back($2);
    }
;

Function:
    FunctionDeclaration {
        $$ = $1;
    }
    |
    FunctionDefinition {
        $$ = $1;
    }
;

FunctionDeclaration:
    FunctionName L_PARENTHESIS FormalArgList R_PARENTHESIS ReturnType SEMICOLON {
       $$ = new FunctionNode(@1.first_line, @1.first_column,
                             $1, $3, $5, nullptr);
    }
;

FunctionDefinition:
    FunctionName L_PARENTHESIS FormalArgList R_PARENTHESIS ReturnType
    CompoundStatement
    END {
        $$ = new FunctionNode(@1.first_line, @1.first_column,
                              $1, $3, $5, $6);
    }
;

FunctionName:
    ID {
        $$ = $1;
    }
;

FormalArgList:
    Epsilon {
        $$ = nullptr;
    }
    |
    FormalArgs {
        $$ = $1;
    }
;

FormalArgs:
    FormalArg {
        $$ = new std::vector<DeclNode*>();
        $$->push_back($1);
    }
    |
    FormalArgs SEMICOLON FormalArg {
        $$ = $1;
        $$->push_back($3);
    }
;

FormalArg:
    IdList COLON Type {
        auto *var_nodes = new std::vector<VariableNode*>();

        for (const auto &info : *$1) {
            var_nodes->push_back(new VariableNode(info.line, info.col,
                                                  info.id, $3, nullptr));
        }

        $$ = new DeclNode(@1.first_line, @1.first_column, var_nodes);
        delete $1;
    }
;

IdList:
    ID {
        $$ = new std::vector<IDInfo>();
        $$->push_back({$1, @1.first_line, @1.first_column});
    }
    |
    IdList COMMA ID {
        $$ = $1;
        $$->push_back({$3, @3.first_line, @3.first_column});
    }
;

ReturnType:
    COLON ScalarType {
        $$ = $2;
    }
    |
    Epsilon {
        $$ = strdup("void");
    }
;

    /*
       Data Types and Declarations
                                   */

Declaration:
    VAR IdList COLON Type SEMICOLON {
        auto *var_nodes = new std::vector<VariableNode*>(); // There are 1 or more id to be assigned to same type

        for (const auto &info : *$2) {
            var_nodes->push_back(new VariableNode(info.line, info.col,
                                                  info.id, $4, nullptr));
        }

        $$ = new DeclNode(@1.first_line, @1.first_column, var_nodes);
        delete $2;
    }
    |
    VAR IdList COLON LiteralConstant SEMICOLON {
        auto *var_nodes = new std::vector<VariableNode*>(); // There are 1 or more id to be assigned to same variable

        for (const auto &info : *$2) {
            var_nodes->push_back(new VariableNode(info.line, info.col,
                                                  info.id, $4->getConstTypeCString(), $4));
        }

        $$ = new DeclNode(@1.first_line, @1.first_column, var_nodes);
        delete $2;
    }  
;

Type:
    ScalarType {
        $$ = $1;
    }
    |
    ArrType {
        $$ = $1;
    }
;

ScalarType:
    INTEGER {
        $$ = strdup("integer");
    }
    |
    REAL {
        $$ = strdup("real");
    }
    |
    STRING {
        $$ = strdup("string");
    }
    |
    BOOLEAN {
        $$ = strdup("boolean");
    }
;

ArrType:
    ArrDecl ScalarType {
        std::string dim = std::string($2) + " " + std::string($1);
        $$ = strdup(dim.c_str());

        free($1);
        free($2);
    }
;

ArrDecl:
    ARRAY INT_LITERAL OF {
        std::string dim = '[' + std::string($2) + ']';
        $$ = strdup(dim.c_str());

        free($2);
    }
    |
    ArrDecl ARRAY INT_LITERAL OF {
        std::string dim = std::string($1) + '[' + std::string($3) + ']';
        $$ = strdup(dim.c_str());

        free($1);
        free($3);
    }
;

LiteralConstant:
    NegOrNot INT_LITERAL {
        std::string val = std::string($1) + std::string($2);
        int int_val = std::stoi(val, nullptr, 0);
        std::string decimal_str = std::to_string(int_val);

        uint32_t start_col = (strcmp($1, "-") == 0) ? @1.first_column : @2.first_column;
        $$ = new ConstantValueNode(@2.first_line, start_col, decimal_str.c_str(), "integer");

        free($1);
        free($2);
    }
    |
    NegOrNot REAL_LITERAL {
        std::string val = std::string($1) + std::string($2);
        double real_val = std::stod(val);
        char buffer[64];
        snprintf(buffer, sizeof(buffer), "%f", real_val);

        uint32_t start_col = (strcmp($1, "-") == 0) ? @1.first_column : @2.first_column;
        $$ = new ConstantValueNode(@2.first_line, start_col, buffer, "real");

        free($1);
        free($2);
    }
    |
    StringAndBoolean {
        $$ = $1;
    }
;

NegOrNot:
    Epsilon {
        $$ = strdup("");
    }
    |
    MINUS {
        $$ = strdup("-");
    }
;

StringAndBoolean:
    STRING_LITERAL {
        $$ = new ConstantValueNode(@1.first_line, @1.first_column, $1, "string");
    }
    |
    TRUE {
        $$ = new ConstantValueNode(@1.first_line, @1.first_column, "true", "boolean");
    }
    |
    FALSE {
        $$ = new ConstantValueNode(@1.first_line, @1.first_column, "false", "boolean");
    }
;

IntegerAndReal:
    INT_LITERAL {
        int int_val = std::stoi($1, nullptr, 0);
        std::string decimal_str = std::to_string(int_val);

        $$ = new ConstantValueNode(@1.first_line, @1.first_column, decimal_str.c_str(), "integer");
        free($1);
    }
    |
    REAL_LITERAL {
        double real_val = std::stod($1);
        char buffer[64];
        snprintf(buffer, sizeof(buffer), "%f", real_val);

        $$ = new ConstantValueNode(@1.first_line, @1.first_column, buffer, "real");
        free($1);
    }
;

    /*
       Statements
                  */

Statement:
    CompoundStatement {
        $$ = $1;
    }
    |
    Simple {
        $$ = $1;
    }
    |
    Condition {
        $$ = $1;
    }
    |
    While {
        $$ = $1;
    }
    |
    For {
        $$ = $1;
    }
    |
    Return {
        $$ = $1;
    }
    |
    FunctionCall {
        $$ = nullptr;
    }
;

CompoundStatement:
    BEGIN
    DeclarationList
    StatementList
    END {
        $$ = new CompoundStatementNode(@1.first_line, @1.first_column, $2, $3);
    }
;

Simple:
    VariableReference ASSIGN Expression SEMICOLON {
        $$ = new AssignmentNode(@2.first_line, @2.first_column, $1, $3);
    }
    |
    PRINT Expression SEMICOLON {
        $$ = new PrintNode(@1.first_line, @1.first_column, $2);
    }
    |
    READ VariableReference SEMICOLON {
        $$ = new ReadNode(@1.first_line, @1.first_column, $2);
    }
;

VariableReference:
    ID ArrRefList {
        $$ = new VariableReferenceNode(@1.first_line, @1.first_column, $1, $2);
    }
;

ArrRefList:
    Epsilon {
        $$ = nullptr;
    }
    |
    ArrRefs {
        $$ = $1;
    }
;

ArrRefs:
    L_BRACKET Expression R_BRACKET {
        $$ = new std::vector<AstNode*>();
        $$->push_back($2);
    }
    |
    ArrRefs L_BRACKET Expression R_BRACKET {
        $$ = $1;
        $$->push_back($3);
    }
;

Condition:
    IF Expression THEN
    CompoundStatement
    ElseOrNot
    END IF {
        $$ = new IfNode(@1.first_line, @1.first_column, $2, $4, $5);
    }
;

ElseOrNot:
    ELSE
    CompoundStatement {
        $$ = $2;
    }
    |
    Epsilon {
        $$ = nullptr;
    }
;

While:
    WHILE Expression DO
    CompoundStatement
    END DO {
        $$ = new WhileNode(@1.first_line, @1.first_column, $2, $4);
    }
;

For:
    FOR ID ASSIGN INT_LITERAL TO INT_LITERAL DO
    CompoundStatement
    END DO {
        // Loop variable declaration
        auto *var_node = new VariableNode(@2.first_line, @2.first_column, $2, "integer", nullptr);
        auto *var_list = new std::vector<VariableNode*>();
        var_list->push_back(var_node);
        auto *loop_decl = new DeclNode(@2.first_line, @2.first_column, var_list);

        // Initial statement
        auto *var_ref = new VariableReferenceNode(@2.first_line, @2.first_column, $2, nullptr);

        int start_val = std::stoi($4, nullptr, 0);
        std::string start_str = std::to_string(start_val);
        auto *init_const = new ConstantValueNode(@4.first_line, @4.first_column, start_str.c_str(), "integer");

        auto *loop_assign = new AssignmentNode(@3.first_line, @3.first_column, var_ref, init_const);

        // Condition
        int end_val = std::stoi($6, nullptr, 0);
        std::string end_str = std::to_string(end_val);
        auto *end_const = new ConstantValueNode(@6.first_line, @6.first_column, end_str.c_str(), "integer");

        $$ = new ForNode(@1.first_line, @1.first_column, loop_decl, loop_assign, end_const, $8);
        
        free($2);
        free($4);
        free($6);
    }
;

Return:
    RETURN Expression SEMICOLON {
        $$ = new ReturnNode(@1.first_line, @1.first_column, $2);
    }
;

FunctionCall:
    FunctionInvocation SEMICOLON {
        $$ = $1;
    }
;

FunctionInvocation:
    ID L_PARENTHESIS ExpressionList R_PARENTHESIS {
        $$ = new FunctionInvocationNode(@1.first_line, @1.first_column, $1, $3);
    }
;

ExpressionList:
    Epsilon {
        $$ = nullptr;
    }
    |
    Expressions {
        $$ = $1;
    }
;

Expressions:
    Expression {
        $$ = new std::vector<AstNode*>();
        $$->push_back($1);
    }
    |
    Expressions COMMA Expression {
        $$ = $1;
        $$->push_back($3);
    }
;

StatementList:
    Epsilon {
        $$ = nullptr;
    }
    |
    Statements {
        $$ = $1;
    }
;

Statements:
    Statement {
        $$ = new std::vector<AstNode*>();
        $$->push_back($1);
    }
    |
    Statements Statement {
        $$ = $1;
        $$->push_back($2);
    }
;

Expression:
    L_PARENTHESIS Expression R_PARENTHESIS {
        $$ = $2;
    }
    |
    MINUS Expression %prec UMINUS {
        $$ = new UnaryOperatorNode(@1.first_line, @1.first_column, "neg", $2);
    }
    |
    Expression MULTIPLY Expression {
        $$ = new BinaryOperatorNode(@2.first_line, @2.first_column, "*", $1, $3);
    }
    |
    Expression DIVIDE Expression {
        $$ = new BinaryOperatorNode(@2.first_line, @2.first_column, "/", $1, $3);
    }
    |
    Expression MOD Expression {
        $$ = new BinaryOperatorNode(@2.first_line, @2.first_column, "mod", $1, $3);
    }
    |
    Expression PLUS Expression {
        $$ = new BinaryOperatorNode(@2.first_line, @2.first_column, "+", $1, $3);
    }
    |
    Expression MINUS Expression {
        $$ = new BinaryOperatorNode(@2.first_line, @2.first_column, "-", $1, $3);
    }
    |
    Expression LESS Expression {
        $$ = new BinaryOperatorNode(@2.first_line, @2.first_column, "<", $1, $3);
    }
    |
    Expression LESS_OR_EQUAL Expression {
        $$ = new BinaryOperatorNode(@2.first_line, @2.first_column, "<=", $1, $3);
    }
    |
    Expression GREATER Expression {
        $$ = new BinaryOperatorNode(@2.first_line, @2.first_column, ">", $1, $3);
    }
    |
    Expression GREATER_OR_EQUAL Expression {
        $$ = new BinaryOperatorNode(@2.first_line, @2.first_column, ">=", $1, $3);
    }
    |
    Expression EQUAL Expression {
        $$ = new BinaryOperatorNode(@2.first_line, @2.first_column, "=", $1, $3);
    }
    |
    Expression NOT_EQUAL Expression {
        $$ = new BinaryOperatorNode(@2.first_line, @2.first_column, "<>", $1, $3);
    }
    |
    NOT Expression {
        $$ = new UnaryOperatorNode(@1.first_line, @1.first_column, "not", $2);
    }
    |
    Expression AND Expression {
        $$ = new BinaryOperatorNode(@2.first_line, @2.first_column, "and", $1, $3);
    }
    |
    Expression OR Expression {
        $$ = new BinaryOperatorNode(@2.first_line, @2.first_column, "or", $1, $3);
    }
    |
    IntegerAndReal {
        $$ = $1;
    }
    |
    StringAndBoolean {
        $$ = $1;
    }
    |
    VariableReference {
        $$ = $1;
    }
    |
    FunctionInvocation {
        $$ = $1;
    }
;

    /*
       misc
            */
Epsilon:
;

%%

void yyerror(const char *msg) {
    fprintf(stderr,
            "\n"
            "|-----------------------------------------------------------------"
            "---------\n"
            "| Error found in Line #%d: %s\n"
            "|\n"
            "| Unmatched token: %s\n"
            "|-----------------------------------------------------------------"
            "---------\n",
            line_num, current_line, yytext);
    exit(-1);
}

int main(int argc, const char *argv[]) {
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <filename> [--dump-ast]\n", argv[0]);
        exit(-1);
    }

    yyin = fopen(argv[1], "r");
    if (yyin == NULL) {
        perror("fopen() failed");
        exit(-1);
    }

    yyparse();

    if (argc >= 3 && strcmp(argv[2], "--dump-ast") == 0) {
        AstDumper ast_dumper;
        root->accept(ast_dumper);
    }

    printf("\n"
           "|--------------------------------|\n"
           "|  There is no syntactic error!  |\n"
           "|--------------------------------|\n");

    delete root;
    fclose(yyin);
    yylex_destroy();
    return 0;
}
