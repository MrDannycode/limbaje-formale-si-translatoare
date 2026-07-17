# C_MODIF2 — Grupa 1

Proiect Flex/Bison care analizeaza si executa subsetul cerut al limbajului C si
poate genera arborele de analiza sintactica in format Graphviz DOT.

## Functionalitati

- identificatori case-sensitive formati din exact o litera (`a` si `A` sunt diferiti);
- constante intregi zecimale, octale si hexazecimale, inclusiv sufixe C
  `U`, `L`, `UL`, `LL` etc.;
- constante reale `float` (sufix `f`/`F`) si `double`;
- operatori aritmetici, relationali, logici, pe biti, deplasari, atribuiri
  simple/compuse, virgula, conditional `?:`, prefix/postfix `++` si `--`;
- instructiuni vida, expresie, bloc, `print`, `if`/`else`, `while` si `for`;
- comentarii `// ...` si `/* ... */` ignorate;
- evaluare cu scurtcircuit pentru `&&`, `||` si `?:`;
- arbore sintactic exportat in format DOT.

Operatorii `%`, `~`, `&`, `|`, `^`, `<<` si `>>` cer operanzi intregi, la fel
ca in C. Citirea unui identificator inaintea primei atribuiri este raportata ca
eroare de executie.

## Compilare

Sunt necesare `gcc`, `flex`, `bison`, `make` si, optional, Graphviz:

```sh
make
```

Rezulta trei comenzi:

- `interpretare` — analizeaza si executa fisierul;
- `arbore` — analizeaza si scrie implicit `arbore.dot`, fara executare;
- `c_modif2` — interfata combinata.

## Utilizare

```sh
./interpretare examples/demo.cmod
./arbore examples/demo.cmod
./c_modif2 --dot arbore.dot examples/demo.cmod
./c_modif2 --dot arbore.dot --no-exec examples/demo.cmod
```

Pentru conversia arborelui intr-o imagine:

```sh
dot -Tpng arbore.dot -o arbore.png
```

Sau direct:

```sh
make png
```

## Testare

```sh
make test
```

Fisierul `examples/demo.cmod` ilustreaza toate constructiile principale.
