/*
 * main.c - the compiler driver.
 *
 *   minic --tokens file.mc   print every token, one per line
 *   minic file.mc            check that the file lexes (the parser and
 *                            code generator come in later stages)
 */
#include <stdio.h>
#include <string.h>

#include "lexer.h"
#include "util.h"

/* Read a whole file into a '\0'-terminated string. Memory comes from
 * alloc(), so freeAll() releases it. "rb" keeps the bytes exactly as
 * they are; the lexer itself skips the '\r' of Windows line endings. */
static char *readFile(const char *path) {
    FILE *f = fopen(path, "rb");
    if (f == NULL) {
        fail(0, "cannot open '%s'", path);
    }
    if (fseek(f, 0, SEEK_END) != 0) {
        fclose(f);
        fail(0, "cannot read '%s'", path);
    }
    long size = ftell(f);
    if (size < 0) {
        fclose(f);
        fail(0, "cannot read '%s'", path);
    }
    rewind(f);

    char *text = alloc((size_t)size + 1); /* +1 for the '\0' */
    size_t got = fread(text, 1, (size_t)size, f);
    fclose(f);
    if (got != (size_t)size) {
        fail(0, "cannot read '%s'", path);
    }
    text[size] = '\0'; /* alloc() zeroes memory, but say it explicitly */

    /* The lexer stops at the first '\0', so one inside the file would
     * silently hide the rest of the program. */
    if (strlen(text) != (size_t)size) {
        fail(0, "'%s' contains a NUL byte", path);
    }
    return text;
}

/* Print one token per line: line number, type, and the source text. */
static void printTokens(const char *source) {
    Lexer lx;
    lexerInit(&lx, source);
    for (;;) {
        Token t = nextToken(&lx);
        printf("%4d  %-6s", t.line, tokenTypeName(t.type));
        if (t.type == TOK_NUM) {
            printf("  %d", t.value);
        } else if (t.type == TOK_IDENT) {
            printf("  %.*s", t.length, t.start);
        }
        printf("\n");
        if (t.type == TOK_EOF) {
            break;
        }
    }
}

/* Lex the whole file without printing, and count the tokens. */
static int countTokens(const char *source) {
    Lexer lx;
    lexerInit(&lx, source);
    int n = 0;
    while (nextToken(&lx).type != TOK_EOF) {
        n++;
    }
    return n;
}

int main(int argc, char **argv) {
    if (argc == 3 && strcmp(argv[1], "--tokens") == 0) {
        printTokens(readFile(argv[2]));
    } else if (argc == 2) {
        int n = countTokens(readFile(argv[1]));
        printf("minic: %s lexed OK (%d tokens). The parser comes next.\n",
               argv[1], n);
    } else {
        fprintf(stderr, "usage: minic [--tokens] file.mc\n");
        return 1;
    }
    freeAll();
    return 0;
}
