# C_MODIF3 — Grupa 2

Aplicatie Flex/Bison pentru analizarea si executarea subsetului C_MODIF3.
Proiectul ofera versiunea interpretativa si generarea arborelui de analiza
sintactica in format Graphviz DOT.

## Cerinte implementate

- identificatori case-sensitive formati din exact o litera;
- constante intregi in bazele 8, 10 si 16, cu sufixe C (`U`, `L`, `UL`, `LL`);
- constante reale `float` si `double`, inclusiv exponentiale si hexazecimale;
- operatorii C numerici: aritmetici, relationali, logici, pe biti, deplasare,
  atribuire simpla/compusa, virgula, `?:`, prefix/postfix `++` si `--`;
- instructiuni vida, expresie, bloc, `println expresie;`, `switch` cu
  `default` optional, `while`, `do-while` si `break;`;
- comentarii `//...` si `/*...*/` ignorate;
- evaluare cu scurtcircuit si fall-through C pentru `switch`;
- arbore sintactic exportat ca fisier DOT.

Operatorii pe biti, deplasarile, modulo, expresia `switch` si etichetele
`case` necesita valori intregi. Un identificator trebuie initializat inainte
de citire.

## Compilare si utilizare

Sunt necesare `gcc`, `flex`, `bison`, `make` si optional Graphviz:

```sh
make
./interpretare examples/demo.cmod3
./arbore examples/demo.cmod3
./c_modif3 --dot arbore.dot examples/demo.cmod3
dot -Tpng arbore.dot -o arbore.png
```

Comanda `arbore` scrie implicit `arbore.dot` fara executare. Interfata
`c_modif3` accepta si optiunile `--dot fisier.dot` si `--no-exec`.

## Testare

```sh
make test
```

Testele verifica interpretarea, arborele, switch/break/fall-through, ambele
bucle, literalurile, comentariile si erorile lexicale/de executie.
