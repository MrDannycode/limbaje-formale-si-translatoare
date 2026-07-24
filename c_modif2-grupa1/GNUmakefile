CC = gcc
CFLAGS = -std=c11 -D_POSIX_C_SOURCE=200809L -Wall -Wextra -Wpedantic -O2
LDLIBS = -lfl -lm

.PHONY: all clean test png run run-dot
all: interpretare arbore c_modif2

interpretare: main.o ast.o lexical_errors.o parser.tab.o lex.yy.o
	$(CC) $(CFLAGS) -o $@ $^ $(LDLIBS)

c_modif2: interpretare
	cp interpretare c_modif2

arbore: main_tree.o ast.o lexical_errors.o parser.tab.o lex.yy.o
	$(CC) $(CFLAGS) -o $@ $^ $(LDLIBS)

main.o: main.c ast.h
	$(CC) $(CFLAGS) -c main.c

main_tree.o: main.c ast.h
	$(CC) $(CFLAGS) -DTREE_ONLY -c main.c -o $@

ast.o: ast.c ast.h
	$(CC) $(CFLAGS) -c ast.c

parser.tab.c: parser.y ast.h
	bison -Wall -d parser.y

parser.tab.h: parser.tab.c
	@:

lex.yy.c: lexer.l parser.tab.h
	flex lexer.l

parser.tab.o: parser.tab.c ast.h
	$(CC) $(CFLAGS) -c parser.tab.c

lex.yy.o: lex.yy.c parser.tab.h
	$(CC) $(CFLAGS) -Wno-unused-function -c lex.yy.c

test: all
	./tests/run_tests.sh

png: arbore examples/demo.cmod
	./arbore examples/demo.cmod
	dot -Tpng arbore.dot -o arbore.png

# Rulare input.txt (sau orice alt fisier specificat cu INPUT=...)
INPUT ?= input.txt

run: c_modif2
	./c_modif2 $(INPUT)

run-dot: c_modif2
	./c_modif2 --dot arbore.dot $(INPUT)
	dot -Tpng arbore.dot -o arbore.png
	@echo "Arborele sintactic salvat in arbore.png"

clean:
	rm -f interpretare arbore c_modif2 *.o lex.yy.c parser.tab.c parser.tab.h arbore.dot arbore.png tests/*.actual tests/*.dot
