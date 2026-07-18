/* Graphviz labels need one escaping layer in addition to C-style strings. */
static void dot_print_string(FILE *out, const unsigned char *data, size_t length)
{
    size_t i;
    fputs("\\\"", out);
    for (i = 0; i < length; ++i) {
        unsigned char c = data[i];
        if (c == '\\') fputs("\\\\\\\\", out);
        else if (c == '"') fputs("\\\\\\\"", out);
        else if (c == '\n') fputs("\\\\n", out);
        else if (c == '\r') fputs("\\\\r", out);
        else if (c == '\t') fputs("\\\\t", out);
        else if (isprint(c)) fputc(c, out);
        else fprintf(out, "\\\\%03o", c);
    }
    fputs("\\\"", out);
}
