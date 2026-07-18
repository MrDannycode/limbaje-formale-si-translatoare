#ifndef AST_H
#define AST_H

#include <stddef.h>

typedef enum {
    N_PROGRAM, N_DECL, N_EXPR, N_STRING, N_NUMBER, N_IDENT, N_UNARY, N_BINARY
} NodeKind;

typedef struct AST AST;
struct AST {
    NodeKind kind;
    char *text;
    unsigned char *bytes;
    size_t length;
    unsigned long number;
    AST *left;
    AST *right;
    AST *next;
};

extern AST *program_root;

AST *ast_node(NodeKind kind, const char *text, AST *left, AST *right);
AST *ast_string(const char *lexeme, int line);
AST *ast_number(const char *lexeme);
AST *ast_ident(char name);
AST *ast_append(AST *list, AST *node);
void ast_free(AST *node);
int ast_execute(AST *root);
int ast_write_dot(AST *root, const char *path);

#endif
