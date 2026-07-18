#include "ast.h"

#include <errno.h>
#include <inttypes.h>
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

typedef struct { Value value; int initialized; } Variable;
static Variable variables[52];
static int runtime_error;

static void *checked_calloc(size_t n, size_t size)
{
    void *p = calloc(n, size);
    if (!p) { fprintf(stderr, "Memorie insuficienta.\n"); exit(EXIT_FAILURE); }
    return p;
}

static char *checked_strdup(const char *s)
{
    size_t n = strlen(s) + 1;
    char *p = checked_calloc(n, 1);
    memcpy(p, s, n);
    return p;
}

AST *ast_node(NodeKind kind, const char *text, AST *a, AST *b, AST *c, AST *d)
{
    AST *node = checked_calloc(1, sizeof(*node));
    node->kind = kind; node->text = checked_strdup(text ? text : "");
    node->a = a; node->b = b; node->c = c; node->d = d;
    return node;
}

AST *ast_number(const char *lexeme)
{
    AST *node = ast_node(N_NUMBER, lexeme, NULL, NULL, NULL, NULL);
    size_t n = strlen(lexeme);
    int real = strpbrk(lexeme, ".eE") != NULL;
    char suffix = n ? lexeme[n - 1] : '\0';
    errno = 0;
    if (real) {
        node->value.number = strtold(lexeme, NULL);
        node->value.kind = suffix == 'f' || suffix == 'F' ? VALUE_FLOAT : VALUE_DOUBLE;
    } else {
        node->value.number = (long double)strtoull(lexeme, NULL, 0);
        node->value.kind = VALUE_INT;
        node->value.is_unsigned = strchr(lexeme, 'u') || strchr(lexeme, 'U');
    }
    if (errno == ERANGE) fprintf(stderr, "Avertisment: constanta '%s' depaseste domeniul numeric.\n", lexeme);
    return node;
}

AST *ast_ident(char name)
{
    char text[2] = { name, '\0' };
    return ast_node(N_IDENT, text, NULL, NULL, NULL, NULL);
}

AST *ast_append(AST *list, AST *node)
{
    AST *last;
    if (!list) return node;
    for (last = list; last->next; last = last->next) { }
    last->next = node;
    return list;
}

void ast_free(AST *node)
{
    if (!node) return;
    ast_free(node->a); ast_free(node->b); ast_free(node->c); ast_free(node->d);
    ast_free(node->next); free(node->text); free(node);
}

static Value int_value(int64_t number)
{
    Value value = { (long double)number, VALUE_INT, 0 };
    return value;
}

static int is_true(Value value) { return value.number != 0.0L; }

static int variable_index(char name)
{
    return name >= 'a' && name <= 'z' ? name - 'a' : 26 + name - 'A';
}

static Variable *lvalue(AST *node)
{
    if (!node || node->kind != N_IDENT) {
        fprintf(stderr, "Eroare de executie: operandul modificat trebuie sa fie un identificator.\n");
        runtime_error = 1;
        return NULL;
    }
    return &variables[variable_index(node->text[0])];
}

static Value eval(AST *node);

static int require_integer(Value left, Value right, const char *op)
{
    if (left.kind != VALUE_INT || right.kind != VALUE_INT) {
        fprintf(stderr, "Eroare de executie: operatorul %s necesita operanzi intregi.\n", op);
        runtime_error = 1;
        return 0;
    }
    return 1;
}

static Value arithmetic(const char *op, Value left, Value right)
{
    Value result = left;
    result.kind = left.kind > right.kind ? left.kind : right.kind;
    result.is_unsigned = left.is_unsigned || right.is_unsigned;
    if (!strcmp(op, "+")) result.number = left.number + right.number;
    else if (!strcmp(op, "-")) result.number = left.number - right.number;
    else if (!strcmp(op, "*")) result.number = left.number * right.number;
    else if (!strcmp(op, "/")) {
        if (right.number == 0.0L) {
            fprintf(stderr, "Eroare de executie: impartire la zero.\n"); runtime_error = 1;
            return int_value(0);
        }
        result.number = left.number / right.number;
        if (result.kind == VALUE_INT) result.number = truncl(result.number);
    } else if (!strcmp(op, "%")) {
        if (!require_integer(left, right, op)) return int_value(0);
        if ((int64_t)right.number == 0) {
            fprintf(stderr, "Eroare de executie: modulo zero.\n"); runtime_error = 1;
            return int_value(0);
        }
        result.number = (int64_t)left.number % (int64_t)right.number;
    } else if (!strcmp(op, "<<") || !strcmp(op, ">>")) {
        if (!require_integer(left, right, op)) return int_value(0);
        if (right.number < 0 || right.number >= 64) {
            fprintf(stderr, "Eroare de executie: deplasare invalida.\n"); runtime_error = 1;
            return int_value(0);
        }
        result.number = !strcmp(op, "<<") ? (int64_t)left.number << (unsigned)right.number
                                           : (int64_t)left.number >> (unsigned)right.number;
    } else if (!strcmp(op, "&") || !strcmp(op, "^") || !strcmp(op, "|")) {
        int64_t a, b;
        if (!require_integer(left, right, op)) return int_value(0);
        a = (int64_t)left.number; b = (int64_t)right.number;
        result.number = !strcmp(op, "&") ? (a & b) : (!strcmp(op, "^") ? (a ^ b) : (a | b));
    }
    return result;
}

static Value eval_binary(AST *node)
{
    Value left = eval(node->a), right;
    const char *op = node->text;
    if (!strcmp(op, "&&")) return int_value(is_true(left) && is_true(eval(node->b)));
    if (!strcmp(op, "||")) return int_value(is_true(left) || is_true(eval(node->b)));
    if (!strcmp(op, ",")) return eval(node->b);
    right = eval(node->b);
    if (!strcmp(op, "==")) return int_value(left.number == right.number);
    if (!strcmp(op, "!=")) return int_value(left.number != right.number);
    if (!strcmp(op, "<"))  return int_value(left.number < right.number);
    if (!strcmp(op, ">"))  return int_value(left.number > right.number);
    if (!strcmp(op, "<=")) return int_value(left.number <= right.number);
    if (!strcmp(op, ">=")) return int_value(left.number >= right.number);
    return arithmetic(op, left, right);
}

static Value eval(AST *node)
{
    Variable *variable;
    Value old_value, right;
    const char *op;
    if (!node || runtime_error) return int_value(0);
    switch (node->kind) {
    case N_NUMBER: return node->value;
    case N_IDENT:
        variable = lvalue(node);
        if (!variable->initialized) {
            fprintf(stderr, "Eroare de executie: identificatorul '%s' nu a fost initializat.\n", node->text);
            runtime_error = 1; return int_value(0);
        }
        return variable->value;
    case N_UNARY:
        op = node->text;
        if (strstr(op, "++") || strstr(op, "--")) {
            variable = lvalue(node->a);
            if (!variable || !variable->initialized) {
                if (variable) fprintf(stderr, "Eroare de executie: identificator neinitializat la %s.\n", op);
                runtime_error = 1; return int_value(0);
            }
            old_value = variable->value;
            variable->value.number += strstr(op, "++") ? 1.0L : -1.0L;
            return !strncmp(op, "postfix", 7) ? old_value : variable->value;
        }
        right = eval(node->a);
        if (!strcmp(op, "+")) return right;
        if (!strcmp(op, "-")) { right.number = -right.number; return right; }
        if (!strcmp(op, "!")) return int_value(!is_true(right));
        if (!strcmp(op, "~")) {
            if (!require_integer(right, int_value(0), op)) return int_value(0);
            return int_value(~(int64_t)right.number);
        }
        return int_value(0);
    case N_BINARY: return eval_binary(node);
    case N_CONDITIONAL: return is_true(eval(node->a)) ? eval(node->b) : eval(node->c);
    case N_ASSIGN:
        variable = lvalue(node->a); right = eval(node->b);
        if (!variable || runtime_error) return int_value(0);
        if (!strcmp(node->text, "=")) variable->value = right;
        else {
            char binary_op[3] = {0};
            size_t length = strlen(node->text);
            if (!variable->initialized) {
                fprintf(stderr, "Eroare de executie: atribuire compusa unui identificator neinitializat.\n");
                runtime_error = 1; return int_value(0);
            }
            memcpy(binary_op, node->text, length - 1);
            variable->value = arithmetic(binary_op, variable->value, right);
        }
        variable->initialized = 1;
        return variable->value;
    default: return int_value(0);
    }
}

static void print_value(Value value)
{
    if (value.kind == VALUE_INT) {
        if (value.is_unsigned) printf("%" PRIu64 "\n", (uint64_t)value.number);
        else printf("%" PRId64 "\n", (int64_t)value.number);
    } else if (value.kind == VALUE_FLOAT) printf("%.7Lg\n", value.number);
    else printf("%.15Lg\n", value.number);
}

typedef enum { FLOW_NORMAL, FLOW_BREAK } ExecFlow;

static ExecFlow execute_statement(AST *node);

static ExecFlow execute_list(AST *statement)
{
    ExecFlow flow;
    for (; statement && !runtime_error; statement = statement->next) {
        flow = execute_statement(statement);
        if (flow != FLOW_NORMAL) return flow;
    }
    return FLOW_NORMAL;
}

static int is_constant_expression(AST *node)
{
    if (!node) return 0;
    switch (node->kind) {
    case N_NUMBER: return 1;
    case N_UNARY:
        return !strstr(node->text, "++") && !strstr(node->text, "--") &&
               is_constant_expression(node->a);
    case N_BINARY:
        return strcmp(node->text, ",") && is_constant_expression(node->a) &&
               is_constant_expression(node->b);
    case N_CONDITIONAL:
        return is_constant_expression(node->a) && is_constant_expression(node->b) &&
               is_constant_expression(node->c);
    default: return 0;
    }
}

static ExecFlow execute_switch(AST *node)
{
    Value selector = eval(node->a), label;
    AST *clause, *previous, *selected = NULL, *default_clause = NULL;
    int default_count = 0;

    if (runtime_error) return FLOW_NORMAL;
    if (selector.kind != VALUE_INT) {
        fprintf(stderr, "Eroare de executie: expresia din switch trebuie sa fie intreaga.\n");
        runtime_error = 1;
        return FLOW_NORMAL;
    }
    for (clause = node->b; clause && !runtime_error; clause = clause->next) {
        if (clause->kind == N_DEFAULT) {
            default_clause = clause;
            ++default_count;
            continue;
        }
        if (!is_constant_expression(clause->a)) {
            fprintf(stderr, "Eroare de executie: eticheta case trebuie sa fie o expresie constanta.\n");
            runtime_error = 1;
            return FLOW_NORMAL;
        }
        label = eval(clause->a);
        if (label.kind != VALUE_INT) {
            fprintf(stderr, "Eroare de executie: eticheta case trebuie sa fie intreaga.\n");
            runtime_error = 1;
            return FLOW_NORMAL;
        }
        for (previous = node->b; previous != clause; previous = previous->next) {
            Value old_label;
            if (previous->kind != N_CASE) continue;
            old_label = eval(previous->a);
            if (label.number == old_label.number) {
                fprintf(stderr, "Eroare de executie: eticheta case duplicata.\n");
                runtime_error = 1;
                return FLOW_NORMAL;
            }
        }
        if (!selected && selector.number == label.number) selected = clause;
    }
    if (default_count > 1) {
        fprintf(stderr, "Eroare de executie: switch contine mai multe ramuri default.\n");
        runtime_error = 1;
        return FLOW_NORMAL;
    }
    if (!selected) selected = default_clause;
    for (clause = selected; clause && !runtime_error; clause = clause->next) {
        AST *body = clause->kind == N_DEFAULT ? clause->a : clause->b;
        if (execute_list(body) == FLOW_BREAK) return FLOW_NORMAL;
    }
    return FLOW_NORMAL;
}

static ExecFlow execute_statement(AST *node)
{
    unsigned long long iterations = 0;
    ExecFlow flow;
    Value value;
    if (!node || runtime_error) return FLOW_NORMAL;
    switch (node->kind) {
    case N_EMPTY: return FLOW_NORMAL;
    case N_EXPR_STMT: (void)eval(node->a); return FLOW_NORMAL;
    case N_PRINT:
        value = eval(node->a);
        if (!runtime_error) print_value(value);
        return FLOW_NORMAL;
    case N_BREAK: return FLOW_BREAK;
    case N_BLOCK:
    case N_PROGRAM: return execute_list(node->a);
    case N_WHILE:
        while (!runtime_error && is_true(eval(node->a))) {
            flow = execute_statement(node->b);
            if (flow == FLOW_BREAK) return FLOW_NORMAL;
            if (++iterations > 10000000ULL) {
                fprintf(stderr, "Eroare de executie: limita de iteratii a fost depasita.\n"); runtime_error = 1;
            }
        }
        return FLOW_NORMAL;
    case N_DO_WHILE:
        do {
            flow = execute_statement(node->b);
            if (flow == FLOW_BREAK) return FLOW_NORMAL;
            if (++iterations > 10000000ULL) {
                fprintf(stderr, "Eroare de executie: limita de iteratii a fost depasita.\n"); runtime_error = 1;
            }
        } while (!runtime_error && is_true(eval(node->a)));
        return FLOW_NORMAL;
    case N_SWITCH: return execute_switch(node);
    default: (void)eval(node); return FLOW_NORMAL;
    }
}

int ast_execute(AST *root)
{
    ExecFlow flow;
    memset(variables, 0, sizeof(variables)); runtime_error = 0;
    flow = execute_statement(root);
    if (flow == FLOW_BREAK && !runtime_error) {
        fprintf(stderr, "Eroare de executie: break folosit in afara unui switch sau a unei bucle.\n");
        runtime_error = 1;
    }
    return runtime_error ? -1 : 0;
}

static void dot_string(FILE *out, const char *text)
{
    const unsigned char *p;
    fputc('"', out);
    for (p = (const unsigned char *)text; *p; ++p) {
        if (*p == '"' || *p == '\\') fputc('\\', out);
        if (*p == '\n') fputs("\\n", out); else fputc(*p, out);
    }
    fputc('"', out);
}

static unsigned dot_node(FILE *out, AST *node, unsigned *counter)
{
    unsigned id, child;
    AST *parts[4];
    int i;
    if (!node) return 0;
    id = (*counter)++;
    fprintf(out, "  n%u [label=", id); dot_string(out, node->text); fputs("];\n", out);
    parts[0] = node->a; parts[1] = node->b; parts[2] = node->c; parts[3] = node->d;
    for (i = 0; i < 4; ++i) if (parts[i]) {
        child = dot_node(out, parts[i], counter);
        fprintf(out, "  n%u -> n%u [label=\"%d\"];\n", id, child, i + 1);
    }
    if (node->next) {
        child = dot_node(out, node->next, counter);
        fprintf(out, "  n%u -> n%u [style=dashed,label=\"urmator\"];\n", id, child);
    }
    return id;
}

int ast_write_dot(AST *root, const char *path)
{
    FILE *out = fopen(path, "w");
    unsigned counter = 0;
    if (!out) { perror(path); return -1; }
    fputs("digraph AST {\n  rankdir=TB;\n  node [shape=box,fontname=\"Helvetica\"];\n", out);
    dot_node(out, root, &counter);
    fputs("}\n", out);
    if (fclose(out) != 0) { perror(path); return -1; }
    return 0;
}
