/*
 * util.c - implementation of the helpers declared in util.h.
 */
#include "util.h"

#include <stdarg.h> /* va_list, va_start, va_end */
#include <stdio.h>  /* fprintf, vfprintf, fputc */
#include <stdlib.h> /* calloc, realloc, free, exit */

/*
 * Every pointer from alloc() is stored in a growable array, so freeAll()
 * can walk the array and free them all in one go.
 */
static void **blocks = NULL;   /* the array of remembered pointers */
static size_t blockCount = 0;  /* how many pointers are stored */
static size_t blockCap = 0;    /* how many pointers fit before growing */

/* Called when the C library cannot give us memory. We cannot use fail()
 * here safely for the tracking array itself, so print and exit directly. */
static NORETURN void outOfMemory(void) {
    fprintf(stderr, "error: out of memory\n");
    freeAll();
    exit(1);
}

void *alloc(size_t n) {
    /* calloc(0) may return NULL legally; ask for at least one byte so a
     * NULL result always means "out of memory". */
    void *p = calloc(1, n ? n : 1);
    if (p == NULL) {
        outOfMemory();
    }

    /* Grow the tracking array when it is full (start at 64, then double). */
    if (blockCount == blockCap) {
        size_t newCap = blockCap ? blockCap * 2 : 64;
        void **grown = realloc(blocks, newCap * sizeof *blocks);
        if (grown == NULL) {
            free(p); /* p is not tracked yet, so free it by hand */
            outOfMemory();
        }
        blocks = grown;
        blockCap = newCap;
    }

    blocks[blockCount++] = p;
    return p;
}

void freeAll(void) {
    for (size_t i = 0; i < blockCount; i++) {
        free(blocks[i]);
    }
    free(blocks);

    /* Reset to the empty state, so calling freeAll() again (or calling
     * alloc() afterwards) is safe. */
    blocks = NULL;
    blockCount = 0;
    blockCap = 0;
}

void fail(int line, const char *fmt, ...) {
    va_list args;

    if (line > 0) {
        fprintf(stderr, "error: line %d: ", line);
    } else {
        fprintf(stderr, "error: ");
    }

    va_start(args, fmt);
    vfprintf(stderr, fmt, args);
    va_end(args);
    fputc('\n', stderr);

    freeAll();
    exit(1);
}
