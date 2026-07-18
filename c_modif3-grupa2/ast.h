#ifndef AST_H
#define AST_H

#include <stdio.h>

typedef enum {
    N_PROGRAM, N_EMPTY, N_BLOCK, N_EXPR_STMT, N_PRINT,
    N_WHILE, N_DO_WHILE, N_SWITCH, N_CASE, N_DEFAULT, N_BREAK,
    N_NUMBER, N_IDENT, N_UNARY, N_BINARY, N_ASSIGN, N_CONDITIONAL
} NodeKind;

typedef enum { VALUE_INT, VALUE_FLOAT, VALUE_DOUBLE } ValueKind;

typedef struct {
    long double number;
    ValueKind kind;
    int is_unsigned;
} Value;

typedef struct AST AST;
struct AST {
    NodeKind kind;
    char *text;
    Value value;
    AST *a, *b, *c, *d;
    AST *next;
};

extern AST *program_root;

AST *ast_node(NodeKind kind, const char *text, AST *a, AST *b, AST *c, AST *d);
AST *ast_number(const char *lexeme);
AST *ast_ident(char name);
AST *ast_append(AST *list, AST *node);
void ast_free(AST *node);
int ast_execute(AST *root);
int ast_write_dot(AST *root, const char *path);

#endif
