/*
 * main.c - the compiler driver.
 *
 *   minic file.mc            compile to LLVM IR and print it
 *   minic file.mc -o out.ll  compile to LLVM IR in out.ll
 *   minic --ast file.mc      print the syntax tree, after the semantic
 *                            checks, with each variable's slot (x#0)
 *   minic --tokens file.mc   print every token, one per line
 *
 * Then:  clang -Wno-override-module out.ll -o prog.exe
 */
#include <stdio.h>
#include <stdlib.h> /* exit */
#include <string.h>

#include "codegen.h"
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

static void usage(void) {
    fprintf(stderr,
            "usage: minic file.mc [-o out.ll]   compile to LLVM IR\n"
            "       minic --ast file.mc         print the checked syntax tree\n"
            "       minic --tokens file.mc      print the tokens\n");
    exit(1);
}

/* Compile: source -> tokens -> tree -> checks -> LLVM IR in `outPath`,
 * or on the screen if outPath is NULL. */
static void compile(const char *inPath, const char *outPath) {
    Stmt *program = parseProgram(readFile(inPath));
    int slots = checkProgram(program);

    if (outPath == NULL) {
        emitProgram(stdout, program, slots);
        return;
    }
    FILE *out = fopen(outPath, "wb");
    if (out == NULL) {
        fail(0, "cannot write '%s'", outPath);
    }
    emitProgram(out, program, slots);
    /* fclose flushes the buffered output; a failure here (e.g. a full
     * disk) would otherwise leave a cut-off .ll file without any error. */
    if (fclose(out) != 0) {
        fail(0, "cannot write '%s'", outPath);
    }
}

int main(int argc, char **argv) {
    if (argc == 3 && strcmp(argv[1], "--tokens") == 0) {
        printTokens(readFile(argv[2]));
    } else if (argc == 3 && strcmp(argv[1], "--ast") == 0) {
        Stmt *program = parseProgram(readFile(argv[2]));
        checkProgram(program);
        printProgram(program);
    } else if (argc == 2 && argv[1][0] != '-') {
        compile(argv[1], NULL);
    } else if (argc == 4 && strcmp(argv[2], "-o") == 0 && argv[1][0] != '-') {
        compile(argv[1], argv[3]);
    } else {
        usage();
    }
    freeAll();
    return 0;
}
