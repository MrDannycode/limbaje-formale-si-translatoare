all: calculator

calculator: lex.yy.c parser.tab.c
	gcc -o calculator lex.yy.c parser.tab.c -lfl

parser.tab.c parser.tab.h: parser.y
	bison -d parser.y

lex.yy.c: lexer.l parser.tab.h
	flex lexer.l

clean:
	rm -f calculator lex.yy.c parser.tab.c parser.tab.h *.o
