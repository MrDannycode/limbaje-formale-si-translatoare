%code requires {
#include "ast.h"
}
%{
#include <stdio.h>
#include <stdlib.h>
#include "ast.h"

int yylex(void);
void yyerror(const char *message);
extern int yylineno;
extern char *yytext;
AST *program_root = NULL;
%}

%define parse.error detailed
%locations

%union {
    char ident;
    char *text;
    AST *node;
}

%token <ident> IDENT
%token <text> NUMBER
%token WHILE DO SWITCH CASE DEFAULT BREAK PRINTLN
%token INC DEC SHL SHR LE GE EQ NE LAND LOR
%token ADD_ASSIGN SUB_ASSIGN MUL_ASSIGN DIV_ASSIGN MOD_ASSIGN
%token SHL_ASSIGN SHR_ASSIGN AND_ASSIGN XOR_ASSIGN OR_ASSIGN

%type <node> program statement statement_list switch_clauses switch_clause case_statements expression
%type <node> assignment conditional logical_or logical_and bitwise_or
%type <node> bitwise_xor bitwise_and equality relational shift additive
%type <node> multiplicative unary postfix primary

%start program

%%

program
    : statement_list              { program_root = ast_node(N_PROGRAM, "program", $1, NULL, NULL, NULL); $$ = program_root; }
    ;

statement_list
    : %empty                 { $$ = NULL; }
    | statement_list statement    { $$ = ast_append($1, $2); }
    ;

statement
    : ';'                         { $$ = ast_node(N_EMPTY, ";", NULL, NULL, NULL, NULL); }
    | expression ';'              { $$ = ast_node(N_EXPR_STMT, "expresie", $1, NULL, NULL, NULL); }
    | PRINTLN expression ';'      { $$ = ast_node(N_PRINT, "println", $2, NULL, NULL, NULL); }
    | '{' statement_list '}'      { $$ = ast_node(N_BLOCK, "bloc", $2, NULL, NULL, NULL); }
    | WHILE '(' expression ')' statement
                                  { $$ = ast_node(N_WHILE, "while", $3, $5, NULL, NULL); }
    | DO statement WHILE '(' expression ')' ';'
                                  { $$ = ast_node(N_DO_WHILE, "do-while", $5, $2, NULL, NULL); }
    | SWITCH '(' expression ')' '{' switch_clauses '}'
                                  { $$ = ast_node(N_SWITCH, "switch", $3, $6, NULL, NULL); }
    | BREAK ';'                   { $$ = ast_node(N_BREAK, "break", NULL, NULL, NULL, NULL); }
    ;

switch_clauses
    : %empty                 { $$ = NULL; }
    | switch_clauses switch_clause { $$ = ast_append($1, $2); }
    ;

switch_clause
    : CASE expression ':' case_statements
                                  { $$ = ast_node(N_CASE, "case", $2, $4, NULL, NULL); }
    | DEFAULT ':' case_statements { $$ = ast_node(N_DEFAULT, "default", $3, NULL, NULL, NULL); }
    ;

case_statements
    : %empty                 { $$ = NULL; }
    | case_statements statement   { $$ = ast_append($1, $2); }
    ;

expression
    : assignment                  { $$ = $1; }
    | expression ',' assignment   { $$ = ast_node(N_BINARY, ",", $1, $3, NULL, NULL); }
    ;

assignment
    : conditional                 { $$ = $1; }
    | unary '=' assignment        { $$ = ast_node(N_ASSIGN, "=", $1, $3, NULL, NULL); }
    | unary ADD_ASSIGN assignment { $$ = ast_node(N_ASSIGN, "+=", $1, $3, NULL, NULL); }
    | unary SUB_ASSIGN assignment { $$ = ast_node(N_ASSIGN, "-=", $1, $3, NULL, NULL); }
    | unary MUL_ASSIGN assignment { $$ = ast_node(N_ASSIGN, "*=", $1, $3, NULL, NULL); }
    | unary DIV_ASSIGN assignment { $$ = ast_node(N_ASSIGN, "/=", $1, $3, NULL, NULL); }
    | unary MOD_ASSIGN assignment { $$ = ast_node(N_ASSIGN, "%=", $1, $3, NULL, NULL); }
    | unary SHL_ASSIGN assignment { $$ = ast_node(N_ASSIGN, "<<=", $1, $3, NULL, NULL); }
    | unary SHR_ASSIGN assignment { $$ = ast_node(N_ASSIGN, ">>=", $1, $3, NULL, NULL); }
    | unary AND_ASSIGN assignment { $$ = ast_node(N_ASSIGN, "&=", $1, $3, NULL, NULL); }
    | unary XOR_ASSIGN assignment { $$ = ast_node(N_ASSIGN, "^=", $1, $3, NULL, NULL); }
    | unary OR_ASSIGN assignment  { $$ = ast_node(N_ASSIGN, "|=", $1, $3, NULL, NULL); }
    ;

conditional
    : logical_or                  { $$ = $1; }
    | logical_or '?' expression ':' conditional
                                  { $$ = ast_node(N_CONDITIONAL, "?:", $1, $3, $5, NULL); }
    ;

logical_or
    : logical_and                 { $$ = $1; }
    | logical_or LOR logical_and  { $$ = ast_node(N_BINARY, "||", $1, $3, NULL, NULL); }
    ;
logical_and
    : bitwise_or                  { $$ = $1; }
    | logical_and LAND bitwise_or { $$ = ast_node(N_BINARY, "&&", $1, $3, NULL, NULL); }
    ;
bitwise_or
    : bitwise_xor                 { $$ = $1; }
    | bitwise_or '|' bitwise_xor  { $$ = ast_node(N_BINARY, "|", $1, $3, NULL, NULL); }
    ;
bitwise_xor
    : bitwise_and                 { $$ = $1; }
    | bitwise_xor '^' bitwise_and { $$ = ast_node(N_BINARY, "^", $1, $3, NULL, NULL); }
    ;
bitwise_and
    : equality                    { $$ = $1; }
    | bitwise_and '&' equality    { $$ = ast_node(N_BINARY, "&", $1, $3, NULL, NULL); }
    ;
equality
    : relational                  { $$ = $1; }
    | equality EQ relational      { $$ = ast_node(N_BINARY, "==", $1, $3, NULL, NULL); }
    | equality NE relational      { $$ = ast_node(N_BINARY, "!=", $1, $3, NULL, NULL); }
    ;
relational
    : shift                       { $$ = $1; }
    | relational '<' shift        { $$ = ast_node(N_BINARY, "<", $1, $3, NULL, NULL); }
    | relational '>' shift        { $$ = ast_node(N_BINARY, ">", $1, $3, NULL, NULL); }
    | relational LE shift         { $$ = ast_node(N_BINARY, "<=", $1, $3, NULL, NULL); }
    | relational GE shift         { $$ = ast_node(N_BINARY, ">=", $1, $3, NULL, NULL); }
    ;
shift
    : additive                    { $$ = $1; }
    | shift SHL additive          { $$ = ast_node(N_BINARY, "<<", $1, $3, NULL, NULL); }
    | shift SHR additive          { $$ = ast_node(N_BINARY, ">>", $1, $3, NULL, NULL); }
    ;
additive
    : multiplicative              { $$ = $1; }
    | additive '+' multiplicative { $$ = ast_node(N_BINARY, "+", $1, $3, NULL, NULL); }
    | additive '-' multiplicative { $$ = ast_node(N_BINARY, "-", $1, $3, NULL, NULL); }
    ;
multiplicative
    : unary                       { $$ = $1; }
    | multiplicative '*' unary    { $$ = ast_node(N_BINARY, "*", $1, $3, NULL, NULL); }
    | multiplicative '/' unary    { $$ = ast_node(N_BINARY, "/", $1, $3, NULL, NULL); }
    | multiplicative '%' unary    { $$ = ast_node(N_BINARY, "%", $1, $3, NULL, NULL); }
    ;
unary
    : postfix                     { $$ = $1; }
    | INC unary                   { $$ = ast_node(N_UNARY, "prefix ++", $2, NULL, NULL, NULL); }
    | DEC unary                   { $$ = ast_node(N_UNARY, "prefix --", $2, NULL, NULL, NULL); }
    | '+' unary                   { $$ = ast_node(N_UNARY, "+", $2, NULL, NULL, NULL); }
    | '-' unary                   { $$ = ast_node(N_UNARY, "-", $2, NULL, NULL, NULL); }
    | '!' unary                   { $$ = ast_node(N_UNARY, "!", $2, NULL, NULL, NULL); }
    | '~' unary                   { $$ = ast_node(N_UNARY, "~", $2, NULL, NULL, NULL); }
    ;
postfix
    : primary                     { $$ = $1; }
    | postfix INC                 { $$ = ast_node(N_UNARY, "postfix ++", $1, NULL, NULL, NULL); }
    | postfix DEC                 { $$ = ast_node(N_UNARY, "postfix --", $1, NULL, NULL, NULL); }
    ;
primary
    : NUMBER                      { $$ = ast_number($1); free($1); }
    | IDENT                       { $$ = ast_ident($1); }
    | '(' expression ')'          { $$ = $2; }
    ;

%%

void yyerror(const char *message)
{
    fprintf(stderr, "Eroare sintactica la linia %d, langa '%s': %s\n",
            yylineno, yytext ? yytext : "sfarsitul fisierului", message);
}
