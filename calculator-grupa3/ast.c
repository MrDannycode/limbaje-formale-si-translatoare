#include "ast.h"

#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <dot_string.inc>

typedef enum { V_ERROR, V_STRING, V_NUMBER } ValueKind;
typedef struct {
    ValueKind kind;
    unsigned char *data;
    size_t length;
    unsigned long number;
} Value;
typedef struct {
    unsigned char *data;
    size_t length;
    int defined;
} Variable;

static Variable variables[52];

static void *xmalloc(size_t n)
{
    void *p = malloc(n ? n : 1);
    if (!p) { fprintf(stderr, "Memorie insuficienta.\n"); exit(EXIT_FAILURE); }
    return p;
}

static char *xstrdup(const char *s)
{
    size_t n = strlen(s) + 1;
    char *p = xmalloc(n);
    memcpy(p, s, n);
    return p;
}

AST *ast_node(NodeKind kind, const char *text, AST *left, AST *right)
{
    AST *node = calloc(1, sizeof(*node));
    if (!node) { fprintf(stderr, "Memorie insuficienta.\n"); exit(EXIT_FAILURE); }
    node->kind = kind;
    node->text = xstrdup(text ? text : "");
    node->left = left;
    node->right = right;
    return node;
}

AST *ast_string(const char *lexeme, int line)
{
    size_t source_len = strlen(lexeme), i = 1, out_len = 0;
    unsigned char *out = xmalloc(source_len + 1);
    AST *node;

    while (i + 1 < source_len) {
        unsigned char c = (unsigned char)lexeme[i++];
        if (c != '\\') { out[out_len++] = c; continue; }
        if (i + 1 > source_len) break;
        c = (unsigned char)lexeme[i++];
        if (c >= '0' && c <= '7') {
            unsigned int value = c - '0';
            int digits = 1;
            while (digits < 3 && i + 1 < source_len && lexeme[i] >= '0' && lexeme[i] <= '7') {
                value = value * 8u + (unsigned int)(lexeme[i++] - '0');
                digits++;
            }
            if (value > UCHAR_MAX) {
                fprintf(stderr, "Escape octal in afara domeniului la linia %d.\n", line);
                free(out);
                return NULL;
            }
            out[out_len++] = (unsigned char)value;
            continue;
        }
        switch (c) {
            case 'a': out[out_len++] = '\a'; break;
            case 'b': out[out_len++] = '\b'; break;
            case 'f': out[out_len++] = '\f'; break;
            case 'n': out[out_len++] = '\n'; break;
            case 'r': out[out_len++] = '\r'; break;
            case 't': out[out_len++] = '\t'; break;
            case 'v': out[out_len++] = '\v'; break;
            case '\\': out[out_len++] = '\\'; break;
            case '"': out[out_len++] = '"'; break;
            case '?': out[out_len++] = '?'; break;
            default:
                fprintf(stderr, "Escape necunoscut '\\%c' la linia %d.\n", c, line);
                free(out);
                return NULL;
        }
    }
    node = ast_node(N_STRING, "sir", NULL, NULL);
    node->bytes = out;
    node->length = out_len;
    return node;
}

AST *ast_number(const char *lexeme)
{
    AST *node = ast_node(N_NUMBER, lexeme, NULL, NULL);
    errno = 0;
    node->number = strtoul(lexeme, NULL, 10);
    if (errno == ERANGE) node->number = ULONG_MAX;
    return node;
}

AST *ast_ident(char name)
{
    char text[2] = { name, '\0' };
    return ast_node(N_IDENT, text, NULL, NULL);
}

AST *ast_append(AST *list, AST *node)
{
    AST *p;
    if (!list) return node;
    for (p = list; p->next; p = p->next) {}
    p->next = node;
    return list;
}

void ast_free(AST *node)
{
    if (!node) return;
    ast_free(node->left);
    ast_free(node->right);
    ast_free(node->next);
    free(node->text);
    free(node->bytes);
    free(node);
}

static int variable_index(char name)
{
    return name >= 'a' && name <= 'z' ? name - 'a' : 26 + name - 'A';
}

static Value value_error(void)
{
    Value v = { V_ERROR, NULL, 0, 0 };
    return v;
}

static Value value_number(unsigned long n)
{
    Value v = { V_NUMBER, NULL, 0, n };
    return v;
}

static Value value_string_copy(const unsigned char *data, size_t length)
{
    Value v = { V_STRING, xmalloc(length + 1), length, 0 };
    if (length && data) memcpy(v.data, data, length);
    v.data[length] = '\0';
    return v;
}

static void value_free(Value *value)
{
    if (value->kind == V_STRING) free(value->data);
    value->data = NULL;
}

static int require_kind(const char *op, Value value, ValueKind kind)
{
    if (value.kind == kind) return 1;
    fprintf(stderr, "Eroare de evaluare: operatorul %s necesita %s.\n",
            op, kind == V_STRING ? "un sir" : "un numar natural");
    return 0;
}

static Value eval(AST *node);

static Value eval_unary(AST *node)
{
    Value operand = eval(node->left), result = value_error();
    size_t i;
    if (operand.kind == V_ERROR) return operand;
    if (!strcmp(node->text, "~")) {
        if (require_kind(node->text, operand, V_STRING)) result = value_number((unsigned long)operand.length);
    } else {
        if (!require_kind(node->text, operand, V_STRING)) { value_free(&operand); return result; }
        result = value_string_copy(operand.data, operand.length);
        if (!strcmp(node->text, "^")) {
            for (i = 0; i < result.length; ++i) {
                if (result.data[i] >= 'a' && result.data[i] <= 'z') result.data[i] -= 'a' - 'A';
                else if (result.data[i] >= 'A' && result.data[i] <= 'Z') result.data[i] += 'a' - 'A';
            }
        } else if (result.length == 0) {
            fprintf(stderr, "Eroare de evaluare: %s nu poate fi aplicat sirului vid.\n", node->text);
            value_free(&result);
            result = value_error();
        } else if (strstr(node->text, "++")) result.data[0]++;
        else if (strstr(node->text, "--")) result.data[0]--;
    }
    value_free(&operand);
    return result;
}

static int bytes_compare(const Value *a, const Value *b)
{
    size_t common = a->length < b->length ? a->length : b->length;
    int cmp = common ? memcmp(a->data, b->data, common) : 0;
    if (cmp) return cmp;
    return a->length < b->length ? -1 : a->length > b->length;
}

static Value eval_binary(AST *node)
{
    Value a = eval(node->left), b, result = value_error();
    const char *op = node->text;
    size_t i, pos = SIZE_MAX;
    if (a.kind == V_ERROR) return a;
    b = eval(node->right);
    if (b.kind == V_ERROR) { value_free(&a); return b; }

    if (!strcmp(op, "+") || !strcmp(op, "-")) {
        if (!require_kind(op, a, V_STRING) || !require_kind(op, b, V_STRING)) goto done;
        if (*op == '+') {
            if (a.length > SIZE_MAX - b.length) { fprintf(stderr, "Rezultat prea mare.\n"); goto done; }
            result = value_string_copy(NULL, a.length + b.length);
            if (a.length) memcpy(result.data, a.data, a.length);
            if (b.length) memcpy(result.data + a.length, b.data, b.length);
        } else {
            if (b.length == 0) result = value_string_copy(a.data, a.length);
            else {
                for (i = 0; i + b.length <= a.length; ++i)
                    if (!memcmp(a.data + i, b.data, b.length)) { pos = i; break; }
                if (pos == SIZE_MAX) result = value_string_copy(a.data, a.length);
                else {
                    result = value_string_copy(NULL, a.length - b.length);
                    if (pos) memcpy(result.data, a.data, pos);
                    if (pos + b.length < a.length)
                        memcpy(result.data + pos, a.data + pos + b.length, a.length - pos - b.length);
                }
            }
        }
    } else if (!strcmp(op, "*")) {
        if (!require_kind(op, a, V_STRING) || !require_kind(op, b, V_NUMBER)) goto done;
        if (b.number == 0) { fprintf(stderr, "Eroare de evaluare: multiplicatorul trebuie sa fie diferit de 0.\n"); goto done; }
        if (a.length && b.number > SIZE_MAX / a.length) { fprintf(stderr, "Rezultat prea mare.\n"); goto done; }
        result = value_string_copy(NULL, a.length * (size_t)b.number);
        for (i = 0; i < (size_t)b.number; ++i) memcpy(result.data + i * a.length, a.data, a.length);
    } else if (!strcmp(op, "/") || !strcmp(op, "#")) {
        if (!require_kind(op, a, V_STRING) || !require_kind(op, b, V_NUMBER)) goto done;
        if (b.number > a.length) {
            fprintf(stderr, "Eroare de evaluare: %lu depaseste lungimea sirului (%zu).\n", b.number, a.length);
            goto done;
        }
        if (*op == '/') result = value_string_copy(a.data + a.length - (size_t)b.number, (size_t)b.number);
        else result = value_string_copy(a.data, (size_t)b.number);
    } else {
        int cmp, truth = 0;
        if (!require_kind(op, a, V_STRING) || !require_kind(op, b, V_STRING)) goto done;
        cmp = bytes_compare(&a, &b);
        if (!strcmp(op, "==")) truth = cmp == 0;
        else if (!strcmp(op, "!=")) truth = cmp != 0;
        else if (!strcmp(op, ">")) truth = cmp > 0;
        else if (!strcmp(op, ">=")) truth = cmp >= 0;
        else if (!strcmp(op, "<")) truth = cmp < 0;
        else if (!strcmp(op, "<=")) truth = cmp <= 0;
        result = value_number((unsigned long)truth);
    }
done:
    value_free(&a);
    value_free(&b);
    return result;
}

static Value eval(AST *node)
{
    Variable *variable;
    if (!node) return value_error();
    switch (node->kind) {
        case N_STRING: return value_string_copy(node->bytes, node->length);
        case N_NUMBER: return value_number(node->number);
        case N_IDENT:
            variable = &variables[variable_index(node->text[0])];
            if (!variable->defined) {
                fprintf(stderr, "Eroare de evaluare: identificatorul '%c' nu este declarat.\n", node->text[0]);
                return value_error();
            }
            return value_string_copy(variable->data, variable->length);
        case N_UNARY: return eval_unary(node);
        case N_BINARY: return eval_binary(node);
        default: return value_error();
    }
}

static void print_escaped(FILE *out, const unsigned char *data, size_t length)
{
    size_t i;
    fputc('"', out);
    for (i = 0; i < length; ++i) {
        unsigned char c = data[i];
        switch (c) {
            case '\\': fputs("\\\\", out); break;
            case '"': fputs("\\\"", out); break;
            case '\n': fputs("\\n", out); break;
            case '\r': fputs("\\r", out); break;
            case '\t': fputs("\\t", out); break;
            case '\a': fputs("\\a", out); break;
            case '\b': fputs("\\b", out); break;
            case '\f': fputs("\\f", out); break;
            case '\v': fputs("\\v", out); break;
            default:
                if (isprint(c)) fputc(c, out);
                else fprintf(out, "\\%03o", c);
        }
    }
    fputc('"', out);
}

int ast_execute(AST *root)
{
    AST *statement;
    int expression_no = 0, failed = 0, i;
    for (i = 0; i < 52; ++i) { free(variables[i].data); memset(&variables[i], 0, sizeof variables[i]); }
    if (!root || root->kind != N_PROGRAM) return 1;
    for (statement = root->left; statement; statement = statement->next) {
        if (statement->kind == N_DECL) {
            Variable *v = &variables[variable_index(statement->left->text[0])];
            if (v->defined) {
                fprintf(stderr, "Eroare: identificatorul '%c' este redeclarat.\n", statement->left->text[0]);
                failed = 1;
                continue;
            }
            v->data = xmalloc(statement->right->length + 1);
            memcpy(v->data, statement->right->bytes, statement->right->length);
            v->data[statement->right->length] = '\0';
            v->length = statement->right->length;
            v->defined = 1;
        } else if (statement->kind == N_EXPR) {
            Value value = eval(statement->left);
            expression_no++;
            if (value.kind == V_ERROR) { failed = 1; continue; }
            printf("Expresia %d = ", expression_no);
            if (value.kind == V_NUMBER) printf("%lu", value.number);
            else print_escaped(stdout, value.data, value.length);
            putchar('\n');
            value_free(&value);
        }
    }
    for (i = 0; i < 52; ++i) { free(variables[i].data); memset(&variables[i], 0, sizeof variables[i]); }
    return failed;
}

static void dot_escape(FILE *out, const char *text)
{
    const unsigned char *p = (const unsigned char *)text;
    for (; *p; ++p) {
        if (*p == '"' || *p == '\\') fputc('\\', out);
        if (*p == '\n') fputs("\\n", out); else fputc(*p, out);
    }
}

static unsigned long dot_node(FILE *out, AST *node, unsigned long *next_id)
{
    unsigned long id = (*next_id)++, child;
    AST *p;
    const char *kind = "nod";
    switch (node->kind) {
        case N_PROGRAM: kind = "PROGRAM"; break;
        case N_DECL: kind = "DECLARATIE"; break;
        case N_EXPR: kind = "EXPRESIE"; break;
        case N_STRING: kind = "SIR"; break;
        case N_NUMBER: kind = "NUMAR"; break;
        case N_IDENT: kind = "IDENT"; break;
        case N_UNARY: kind = "UNAR"; break;
        case N_BINARY: kind = "BINAR"; break;
    }
    fprintf(out, "  n%lu [label=\"%s", id, kind);
    if (node->kind == N_STRING) {
        fputs("\\n", out);
        dot_print_string(out, node->bytes, node->length);
    } else if (node->text && strcmp(node->text, "program") && strcmp(node->text, "expresie") && strcmp(node->text, "declaratie")) {
        fputs("\\n", out); dot_escape(out, node->text);
    }
    fputs("\"] ;\n", out);
    if (node->left) {
        child = dot_node(out, node->left, next_id);
        fprintf(out, "  n%lu -> n%lu [label=\"stanga\"];\n", id, child);
    }
    if (node->right) {
        child = dot_node(out, node->right, next_id);
        fprintf(out, "  n%lu -> n%lu [label=\"dreapta\"];\n", id, child);
    }
    if (node->kind == N_PROGRAM) {
        for (p = node->left ? node->left->next : NULL; p; p = p->next) {
            child = dot_node(out, p, next_id);
            fprintf(out, "  n%lu -> n%lu;\n", id, child);
        }
    }
    return id;
}

int ast_write_dot(AST *root, const char *path)
{
    FILE *out = fopen(path, "w");
    unsigned long next_id = 0;
    if (!out) { perror(path); return 1; }
    fputs("digraph ArboreSintactic {\n  rankdir=TB;\n  node [shape=box, fontname=\"Arial\"];\n", out);
    if (root) dot_node(out, root, &next_id);
    fputs("}\n", out);
    if (fclose(out) != 0) { perror(path); return 1; }
    return 0;
}
