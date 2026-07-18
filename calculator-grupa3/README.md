# Calculator de expresii cu siruri — Grupa 3

Proiect Flex/Bison care analizeaza si evalueaza expresii cu siruri de
caractere si genereaza arborele sintactic in format Graphviz DOT.

## Functionalitati

- identificatori case-sensitive din exact o litera si declaratii multiple;
- siruri in stil C, inclusiv `\"`, `\\`, caractere escape si coduri octale;
- numere naturale, necesare operatiilor `*`, `/` si `#`;
- operatorii prefix/postfix `++`, `--`, unarii `~`, `^`, concatenare,
  diferenta, multiplicare, selectie de la inceput/sfarsit si comparatii;
- prioritatile si asociativitatile din enunt;
- cate un rezultat afisat pentru fiecare expresie si export grafic al AST-ului;
- erori pentru identificatori nedeclarati/redeclarati, tipuri incompatibile,
  escape-uri invalide si dimensiuni imposibile.

Operatorii `++` si `--` sunt transformari pure: atat forma prefixata, cat si
cea postfixata returneaza sirul cu primul caracter modificat, fara a schimba
valoarea identificatorului declarat. Diferenta elimina prima aparitie a
subsirului; daca acesta nu apare, sirul initial ramane neschimbat.

## Compilare si rulare

Sunt necesare `gcc`, `flex`, `bison`, `make` si, pentru imagine, Graphviz:

```sh
make
./interpretare examples/demo.str
./interpretare --dot arbore.dot examples/demo.str
dot -Tpng arbore.dot -o arbore.png
```

Executabilul `arbore` genereaza implicit `arbore.dot`, fara evaluare:

```sh
./arbore examples/demo.str
make png
```

## Testare

```sh
make test
```
