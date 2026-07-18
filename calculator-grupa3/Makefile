CC = gcc
CFLAGS = -std=c11 -D_POSIX_C_SOURCE=200809L -Wall -Wextra -Wpedantic -O2 -I.
LDLIBS = -lfl

.PHONY: all clean test png
all: interpretare arbore calculator

interpretare: main.o ast.o parser.tab.o lex.yy.o
	$(CC) $(CFLAGS) -o $@ $^ $(LDLIBS)

calculator: interpretare
	cp interpretare calculator

arbore: main_tree.o ast.o parser.tab.o lex.yy.o
	$(CC) $(CFLAGS) -o $@ $^ $(LDLIBS)

main.o: main.c ast.h
	$(CC) $(CFLAGS) -c main.c

main_tree.o: main.c ast.h
	$(CC) $(CFLAGS) -DTREE_ONLY -c main.c -o $@

ast.o: ast.c ast.h dot_string.inc
	$(CC) $(CFLAGS) -c ast.c

parser.tab.c parser.tab.h: parser.y ast.h
	bison -Wall -d parser.y

lex.yy.c: lexer.l parser.tab.h
	flex lexer.l

parser.tab.o: parser.tab.c ast.h
	$(CC) $(CFLAGS) -c parser.tab.c

lex.yy.o: lex.yy.c parser.tab.h
	$(CC) $(CFLAGS) -Wno-unused-function -c lex.yy.c

test: all
	./tests/run_tests.sh

png: arbore examples/demo.str
	./arbore examples/demo.str
	dot -Tpng arbore.dot -o arbore.png

clean:
	rm -f interpretare arbore calculator *.o lex.yy.c parser.tab.c parser.tab.h arbore.dot arbore.png tests/*.actual tests/*.dot tests/precedence.str tests/runtime_error.str
