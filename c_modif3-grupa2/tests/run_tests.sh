#!/bin/sh
set -eu

./interpretare examples/demo.cmod3 > tests/demo.actual
diff -u tests/expected.txt tests/demo.actual

./arbore --dot tests/demo.dot examples/demo.cmod3
test -s tests/demo.dot
grep -q 'label="switch"' tests/demo.dot
grep -q 'label="do-while"' tests/demo.dot
grep -q 'label="while"' tests/demo.dot
grep -q 'label="println"' tests/demo.dot

if ./interpretare tests/bad_identifier.cmod3 >/dev/null 2>&1; then
    echo "Test esuat: identificatorul lung a fost acceptat." >&2
    exit 1
fi
if ./interpretare tests/unclosed_comment.cmod3 >/dev/null 2>&1; then
    echo "Test esuat: comentariul neinchis a fost acceptat." >&2
    exit 1
fi
if ./interpretare tests/break_outside.cmod3 >/dev/null 2>&1; then
    echo "Test esuat: break in afara unei structuri a fost acceptat." >&2
    exit 1
fi

if ./interpretare tests/nonconstant_case.cmod3 >/dev/null 2>&1; then
    echo "Test esuat: case neconstant a fost acceptat." >&2
    exit 1
fi
if ./interpretare tests/duplicate_case.cmod3 >/dev/null 2>&1; then
    echo "Test esuat: etichetele case duplicate au fost acceptate." >&2
    exit 1
fi

echo "Toate testele au trecut."
