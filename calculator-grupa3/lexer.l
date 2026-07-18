%option noyywrap yylineno nounput noinput

%{
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "parser.tab.h"

int lexical_errors = 0;

static char *copy_text(const char *s)
{
    size_t n = strlen(s) + 1;
    char *p = malloc(n);
    if (!p) { fprintf(stderr, "Memorie insuficienta.\n"); exit(EXIT_FAILURE); }
    memcpy(p, s, n);
    return p;
}
%}

STRCHAR     ([^"\\\n]|\\[0-7]{1,3}|\\.)

%%

[ \t\r\f\v]+                 { }
\n                           { }
"//"[^\n]*                   { }

"++"                         { return INC; }
"--"                         { return DEC; }
"=="                         { return EQ; }
"!="                         { return NE; }
"<="                         { return LE; }
">="                         { return GE; }

\"{STRCHAR}*\"                { yylval.text = copy_text(yytext); return STRING; }
\"{STRCHAR}*                  { fprintf(stderr, "Sir neinchis la linia %d.\n", yylineno); lexical_errors++; }
[0-9]+                       { yylval.text = copy_text(yytext); return NUMBER; }
[A-Za-z]                     { yylval.ident = yytext[0]; return IDENT; }
[A-Za-z_][A-Za-z0-9_]*       { fprintf(stderr, "Identificator invalid '%s' la linia %d (este permisa o singura litera).\n", yytext, yylineno); lexical_errors++; return yytext[0]; }
[(),;+*/#\-=~^<>]            { return yytext[0]; }
.                            { fprintf(stderr, "Caracter invalid '%s' la linia %d.\n", yytext, yylineno); lexical_errors++; return yytext[0]; }

%%
