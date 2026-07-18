#include "ast.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern FILE *yyin;
extern int yyparse(void);
extern int yylineno;
extern int lexical_errors;

static void usage(const char *program)
{
    fprintf(stderr,
        "Utilizare: %s [--dot fisier.dot] [--no-exec] program.cmod3\n"
        "  --dot      scrie arborele sintactic in format Graphviz DOT\n"
        "  --no-exec  verifica si genereaza arborele fara executare\n", program);
}

int main(int argc, char **argv)
{
    const char *source = NULL;
    const char *dot_path = NULL;
    int execute = 1, parse_result, result = EXIT_SUCCESS, i;

#ifdef TREE_ONLY
    execute = 0;
    dot_path = "arbore.dot";
#endif
    for (i = 1; i < argc; ++i) {
        if (!strcmp(argv[i], "--dot")) {
            if (++i >= argc) { usage(argv[0]); return EXIT_FAILURE; }
            dot_path = argv[i];
        } else if (!strcmp(argv[i], "--no-exec")) {
            execute = 0;
        } else if (argv[i][0] == '-' || source) {
            usage(argv[0]);
            return EXIT_FAILURE;
        } else source = argv[i];
    }
    if (!source) { usage(argv[0]); return EXIT_FAILURE; }

    yyin = fopen(source, "r");
    if (!yyin) { perror(source); return EXIT_FAILURE; }
    yylineno = 1;
    parse_result = yyparse();
    fclose(yyin);
    if (parse_result || lexical_errors || !program_root) {
        ast_free(program_root);
        return EXIT_FAILURE;
    }
    if (dot_path && ast_write_dot(program_root, dot_path) != 0)
        result = EXIT_FAILURE;
    else if (dot_path)
        fprintf(stderr, "Arborele sintactic a fost scris in %s.\n", dot_path);
    if (execute && ast_execute(program_root) != 0)
        result = EXIT_FAILURE;
    ast_free(program_root);
    return result;
}
