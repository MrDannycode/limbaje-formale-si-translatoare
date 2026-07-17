%%
[0-9]+  { printf("NUMBER: %s\n", yytext); }
.       { }
\n      { }
%%
int main() { yylex(); return 0; }
int yywrap() { return 1; }
