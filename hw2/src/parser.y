%{
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

extern int32_t line_num;    /* declared in scanner.l */
extern char current_line[]; /* declared in scanner.l */
extern FILE *yyin;          /* declared by lex */
extern char *yytext;        /* declared by lex */

extern int yylex(void);
static void yyerror(const char *msg);
extern int yylex_destroy(void);
%}

%token ',' ';' ':' '(' ')' '[' ']'
%token '+' '-' '*' '/' '%'
%token ASSIGN LT LET NT GET GT EQUAL AND OR NOT
%token KW_VAR KW_ARRAY KW_OF KW_BOOL KW_INT KW_REAL KW_STRING
%token KW_TRUE KW_FALSE
%token KW_DEF KW_RETURN
%token KW_BEGIN KW_END
%token KW_WHILE KW_DO
%token KW_IF KW_THEN KW_ELSE
%token KW_FOR KW_TO
%token KW_PRINT KW_READ
%token ID
%token INTEGER OCT_INTEGER
%token FLOAT
%token SCIENTIFIC
%token STRING_LITERAL

// right precedence for assigment III
%left AND OR NOT
%left LT LET NT GET GT EQUAL
%left '-'
%left '+'
%left '/' '%'
%left '*'
%nonassoc UMINUS

%%

Program: ID ';' Declarations_list Functions_list compound_statement KW_END ;

// Functions
Functions:
        function_header
        | function_declaration
        | function_definition
        ;
Functions_list: /* empty */
            | Functions_list Functions
            ;
function_header: 
        ID '(' argument_list ')' ':' scalar_type 
        | ID '(' argument_list ')'
        ;
argument_list: /* empty */
            | formal_argument optional_argument_list
            ;
optional_argument_list: /* empty */
                    | optional_argument_list ';' formal_argument
                    ;
function_declaration: function_header ';'
function_definition: function_header compound_statement KW_END ;

formal_argument: identifier_list ':' type ;

// Declarations
Declarations:
            variable_declaration
            | constant_declaration
            ;
Declarations_list: /* empty */
    | Declarations_list Declarations
    ;
variable_declaration: KW_VAR identifier_list ':' type ';' ;
constant_declaration:
                    KW_VAR identifier_list ':' optional_minus integer_literal ';'
                    | KW_VAR identifier_list ':' optional_minus real_literal ';'
                    | KW_VAR identifier_list ':' string_literal ';'
                    | KW_VAR identifier_list ':' boolean_literal ';'
                    ;
optional_minus: /* empty */
            | '-'
            ;

// Types
type:
    scalar_type
    | array_type
    ;
scalar_type:
            KW_INT
            | KW_REAL
            | KW_STRING
            | KW_BOOL
            ;
array_type: KW_ARRAY integer_literal KW_OF type ;

// Statements
Statement:
        simple_statement
        | conditional_statement
        | function_call_statement
        | loop_statement
        | return_statement
        | compound_statement
        ;
Statements_list: /* empty */
                | Statements_list Statement
                ;
simple_statement: 
            assignment
            | print_statement
            | read_statement
            ;
conditional_statement: 
                KW_IF expression KW_THEN compound_statement KW_ELSE compound_statement KW_END KW_IF
                | KW_IF expression KW_THEN compound_statement KW_END KW_IF
                ;
function_call_statement: function_call ';' ;
loop_statement: 
            while_statement
            | for_statement
            ;
return_statement: KW_RETURN expression ';' ;
compound_statement: KW_BEGIN Declarations_list Statements_list KW_END ;

assignment: variable_reference ASSIGN expression ';' ;
print_statement: KW_PRINT expression ';' ;
read_statement: KW_READ variable_reference ';' ;
while_statement: KW_WHILE expression KW_DO compound_statement KW_END KW_DO ;
for_statement: KW_FOR ID ASSIGN integer_literal KW_TO integer_literal KW_DO compound_statement KW_END KW_DO ;

// Expressions
expression: 
        literal_constant
        | variable_reference
        | function_call
        | '(' expression ')'
        /* Unary Operations */
        | '-' expression %prec UMINUS
        | NOT expression
        | expression '+' expression
        | expression '-' expression
        | expression '*' expression
        | expression '/' expression
        | expression '%' expression
        | expression AND expression
        | expression OR expression
        | expression LT expression
        | expression LET expression
        | expression NT expression
        | expression GET expression
        | expression GT expression
        | expression EQUAL expression
        ;
expression_list_brackets: /* empty */
            | expression_list_brackets '[' expression ']'
            ;
expression_list_comma: /* empty */
            | expression_list_comma ',' expression
            ;
optional_expression_list_comma: /* empty */
            | expression expression_list_comma
            ;
literal_constant:
            integer_literal
            | real_literal
            | string_literal
            | boolean_literal
            ;
variable_reference: ID expression_list_brackets ;
function_call: ID '(' optional_expression_list_comma ')' ;
unary_operation: unary_operator expression ;

integer_literal: 
            OCT_INTEGER
            | INTEGER
            ;
real_literal:
            FLOAT
            | SCIENTIFIC
            ;
string_literal: STRING_LITERAL ;
boolean_literal:
            KW_TRUE
            | KW_FALSE
            ;
unary_operator: '-' | NOT ;
additive: '+' | '-'
MulDivMod: '*' | '/' | '%'
logical: AND | OR
relational: LT | LET | NT | GET | GT | EQUAL


// identifiers
identifier_list: /* empty */
            | ID optional_identifier_list
            ;
optional_identifier_list: /* empty */
                    | optional_identifier_list ',' ID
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
    if (argc != 2) {
        fprintf(stderr, "Usage: %s <filename>\n", argv[0]);
        exit(-1);
    }

    yyin = fopen(argv[1], "r");
    if (yyin == NULL) {
        perror("fopen() failed");
        exit(-1);
    }

    yyparse();

    fclose(yyin);
    yylex_destroy();

    printf("\n"
           "|--------------------------------|\n"
           "|  There is no syntactic error!  |\n"
           "|--------------------------------|\n");
    return 0;
}
