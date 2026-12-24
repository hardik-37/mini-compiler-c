/*
 * main.c - the compiler driver.
 *
 *   minic --tokens file.mc   print every token, one per line
 *   minic --ast file.mc      print the syntax tree, after the semantic
 *                            checks, with each variable's slot (x#0)
 *   minic file.mc            parse and check the file (the code
 *                            generator comes in a later stage)
 */
#include <stdio.h>
#include <string.h>

#include "lexer.h"
#include "parser.h"
#include "sema.h"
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

/* Count the top-level statements of a program. */
static int countStatements(const Stmt *s) {
    int n = 0;
    for (; s != NULL; s = s->next) {
        n++;
    }
    return n;
}

int main(int argc, char **argv) {
    if (argc == 3 && strcmp(argv[1], "--tokens") == 0) {
        printTokens(readFile(argv[2]));
    } else if (argc == 3 && strcmp(argv[1], "--ast") == 0) {
        Stmt *program = parseProgram(readFile(argv[2]));
        checkProgram(program);
        printProgram(program);
    } else if (argc == 2) {
        Stmt *program = parseProgram(readFile(argv[1]));
        int slots = checkProgram(program);
        int n = countStatements(program);
        printf("minic: %s checked OK (%d statement%s, %d variable%s). "
               "Code generation comes next.\n", argv[1],
               n, n == 1 ? "" : "s", slots, slots == 1 ? "" : "s");
    } else {
        fprintf(stderr, "usage: minic [--tokens | --ast] file.mc\n");
        return 1;
    }
    freeAll();
    return 0;
}
