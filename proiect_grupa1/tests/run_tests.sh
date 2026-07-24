#!/bin/sh
set -eu

./interpretare examples/demo.cmod > tests/demo.actual
diff -u tests/expected.txt tests/demo.actual
./arbore --dot tests/demo.dot examples/demo.cmod
test -s tests/demo.dot
grep -q 'label="for"' tests/demo.dot
grep -q 'label="while"' tests/demo.dot
echo "Toate testele au trecut."
