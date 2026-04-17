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
%token ASSIGN LT LFT NT GET GT EQUAL AND OR NOT
%token VAR ARRAY OF BOOL INT REAL STRING
%token RIGHT WRONG
%token DEF return
%token BEGIN END
%token WHILE DO
%token IF THEN ELSE
%token FOR TO
%token PRINT READ
%token ID
%token INTEGER OCT_INTEGER
%token FLOAT
%token SCIENTIFIC

%left '+' '-'
%left '*' '/' '%'

%%

Program: ID ';' Declarations Functions compound_statement END ;
ProgramName: ID

// Functions
Functions:
        function_header
        | function_declaration
        | function_definition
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
function_definition: function_header compound_statement END;

formal_argument: identifier_list ':' type
scalar_type:

Declarations:
compound_statement:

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
