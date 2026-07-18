%option noyywrap yylineno nounput noinput
%x COMMENT

%{
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "parser.tab.h"

extern int lexical_errors;

static char *copy_text(const char *s)
{
    size_t n = strlen(s) + 1;
    char *p = malloc(n);
    if (!p) { fprintf(stderr, "Memorie insuficienta.\n"); exit(EXIT_FAILURE); }
    memcpy(p, s, n);
    return p;
}
%}

DIGIT       [0-9]
HEXDIGIT    [0-9a-fA-F]
EXP         [eE][+-]?{DIGIT}+
HEXP        [pP][+-]?{DIGIT}+
FSUFFIX     [fFlL]
ISUFFIX     (([uU]([lL]{1,2})?)|(([lL]{1,2})[uU]?))
FLOATNUM    ((({DIGIT}+\.{DIGIT}*)|(\.{DIGIT}+))({EXP})?|{DIGIT}+{EXP}){FSUFFIX}?
HEXFLOAT    0[xX](({HEXDIGIT}+\.{HEXDIGIT}*)|(\.{HEXDIGIT}+)|{HEXDIGIT}+){HEXP}{FSUFFIX}?
HEXNUM      0[xX]{HEXDIGIT}+{ISUFFIX}?
OCTNUM      0[0-7]*{ISUFFIX}?
DECNUM      [1-9]{DIGIT}*{ISUFFIX}?

%%

[ \t\r\f\v]+               { }
\n                         { }
"//"[^\n]*                 { }
"/*"                       { BEGIN(COMMENT); }
<COMMENT>"*/"              { BEGIN(INITIAL); }
<COMMENT>\n                { }
<COMMENT>.                 { }
<COMMENT><<EOF>>           { fprintf(stderr, "Comentariu neinchis la linia %d.\n", yylineno); lexical_errors++; return 0; }

"while"                    { return WHILE; }
"do"                       { return DO; }
"switch"                   { return SWITCH; }
"case"                     { return CASE; }
"default"                  { return DEFAULT; }
"break"                    { return BREAK; }
"println"                  { return PRINTLN; }

"<<="                      { return SHL_ASSIGN; }
">>="                      { return SHR_ASSIGN; }
"++"                       { return INC; }
"--"                       { return DEC; }
"<<"                       { return SHL; }
">>"                       { return SHR; }
"<="                       { return LE; }
">="                       { return GE; }
"=="                       { return EQ; }
"!="                       { return NE; }
"&&"                       { return LAND; }
"||"                       { return LOR; }
"+="                       { return ADD_ASSIGN; }
"-="                       { return SUB_ASSIGN; }
"*="                       { return MUL_ASSIGN; }
"/="                       { return DIV_ASSIGN; }
"%="                       { return MOD_ASSIGN; }
"&="                       { return AND_ASSIGN; }
"^="                       { return XOR_ASSIGN; }
"|="                       { return OR_ASSIGN; }

{HEXFLOAT}                 { yylval.text = copy_text(yytext); return NUMBER; }
{FLOATNUM}                 { yylval.text = copy_text(yytext); return NUMBER; }
{HEXNUM}                   { yylval.text = copy_text(yytext); return NUMBER; }
{OCTNUM}                   { yylval.text = copy_text(yytext); return NUMBER; }
{DECNUM}                   { yylval.text = copy_text(yytext); return NUMBER; }

[A-Za-z]                   { yylval.ident = yytext[0]; return IDENT; }
[A-Za-z_][A-Za-z0-9_]*     { fprintf(stderr, "Identificator invalid '%s' la linia %d (este permisa o singura litera).\n", yytext, yylineno); lexical_errors++; return yytext[0]; }
0[0-9]+                    { fprintf(stderr, "Constanta octala invalida '%s' la linia %d.\n", yytext, yylineno); lexical_errors++; return yytext[0]; }
[(){};,+\-*/%<>=!~&|^?:]  { return yytext[0]; }
.                          { fprintf(stderr, "Caracter invalid '%s' la linia %d.\n", yytext, yylineno); lexical_errors++; return yytext[0]; }

%%
