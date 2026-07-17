/*
 * Separarea pastreaza evaluatorul lizibil si corecteaza distinctia dintre
 * cifra hexazecimala E si exponentul unei constante reale.
 */
#include <string.h>

static char *numeric_real_marker(const char *text, const char *markers)
{
    char *found;
    if (text[0] == '0' && (text[1] == 'x' || text[1] == 'X')) {
        found = strchr(text, '.');
        if (!found) found = strchr(text, 'p');
        if (!found) found = strchr(text, 'P');
        return found;
    }
    return strpbrk(text, markers);
}

#define strpbrk numeric_real_marker
#include "ast_runtime.inc"
