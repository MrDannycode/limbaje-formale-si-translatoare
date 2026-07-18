#!/bin/sh
set -eu

cd "$(dirname "$0")/.."
./interpretare examples/demo.str > tests/demo.actual
diff -u tests/expected.txt tests/demo.actual
./arbore examples/demo.str
test -s arbore.dot
grep -q 'BINAR' arbore.dot
grep -q 'prefix ++' arbore.dot

printf '%s\n' 'x="a"; x+"b"*2;' > tests/precedence.str
./interpretare tests/precedence.str > tests/precedence.actual
grep -q 'Expresia 1 = "abb"' tests/precedence.actual

printf '%s\n' '"abc"/4;' > tests/runtime_error.str
if ./interpretare tests/runtime_error.str >/dev/null 2>&1; then
    echo "Test esuat: eroarea de evaluare nu a fost detectata." >&2
    exit 1
fi

echo "Toate testele au trecut."
