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
%token <text> STRING NUMBER
%token INC DEC EQ NE LE GE

%type <node> program statements statement declaration_list declaration expression
%type <node> relational additive multiplicative unary postfix primary

%start program

%%

program
    : statements { program_root = ast_node(N_PROGRAM, "program", $1, NULL); $$ = program_root; }
    ;

statements
    : %empty                 { $$ = NULL; }
    | statements statement   { $$ = ast_append($1, $2); }
    ;

statement
    : declaration_list ';'   { $$ = $1; }
    | expression ';'         { $$ = ast_node(N_EXPR, "expresie", $1, NULL); }
    ;

declaration_list
    : declaration                      { $$ = $1; }
    | declaration_list ',' declaration { $$ = ast_append($1, $3); }
    ;

declaration
    : IDENT '=' STRING {
          AST *value = ast_string($3, @3.first_line);
          free($3);
          if (!value) YYERROR;
          $$ = ast_node(N_DECL, "declaratie", ast_ident($1), value);
      }
    ;

/* Relationalii au prioritatea minima si sunt asociativi la dreapta. */
expression
    : relational { $$ = $1; }
    ;

relational
    : additive                 { $$ = $1; }
    | additive EQ relational   { $$ = ast_node(N_BINARY, "==", $1, $3); }
    | additive NE relational   { $$ = ast_node(N_BINARY, "!=", $1, $3); }
    | additive '>' relational  { $$ = ast_node(N_BINARY, ">", $1, $3); }
    | additive GE relational   { $$ = ast_node(N_BINARY, ">=", $1, $3); }
    | additive '<' relational  { $$ = ast_node(N_BINARY, "<", $1, $3); }
    | additive LE relational   { $$ = ast_node(N_BINARY, "<=", $1, $3); }
    ;

additive
    : multiplicative              { $$ = $1; }
    | additive '+' multiplicative { $$ = ast_node(N_BINARY, "+", $1, $3); }
    | additive '-' multiplicative { $$ = ast_node(N_BINARY, "-", $1, $3); }
    ;

multiplicative
    : unary                    { $$ = $1; }
    | multiplicative '*' unary { $$ = ast_node(N_BINARY, "*", $1, $3); }
    | multiplicative '/' unary { $$ = ast_node(N_BINARY, "/", $1, $3); }
    | multiplicative '#' unary { $$ = ast_node(N_BINARY, "#", $1, $3); }
    ;

/* Prefixele sunt asociative la dreapta. */
unary
    : postfix       { $$ = $1; }
    | INC unary     { $$ = ast_node(N_UNARY, "prefix ++", $2, NULL); }
    | DEC unary     { $$ = ast_node(N_UNARY, "prefix --", $2, NULL); }
    | '~' unary     { $$ = ast_node(N_UNARY, "~", $2, NULL); }
    | '^' unary     { $$ = ast_node(N_UNARY, "^", $2, NULL); }
    ;

postfix
    : primary       { $$ = $1; }
    | postfix INC   { $$ = ast_node(N_UNARY, "postfix ++", $1, NULL); }
    | postfix DEC   { $$ = ast_node(N_UNARY, "postfix --", $1, NULL); }
    ;

primary
    : STRING {
          $$ = ast_string($1, @1.first_line);
          free($1);
          if (!$$) YYERROR;
      }
    | NUMBER          { $$ = ast_number($1); free($1); }
    | IDENT           { $$ = ast_ident($1); }
    | '(' expression ')' { $$ = $2; }
    ;

%%

void yyerror(const char *message)
{
    fprintf(stderr, "Eroare sintactica la linia %d, langa '%s': %s\n",
            yylineno, yytext && *yytext ? yytext : "sfarsitul fisierului", message);
}
