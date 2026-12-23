/*
 * main.c - TEMPORARY PLACEHOLDER.
 *
 * This file only exists so the Makefile has something to build and so we
 * can check that util.c works. Replace it with the real compiler driver
 * (read source -> lex -> parse -> emit LLVM IR) when that is written.
 */
#include <stdio.h>
#include <string.h>

#include "util.h"

int main(void) {
    /* Make a few allocations of different sizes and use them. */
    char *name = alloc(16);
    int *numbers = alloc(10 * sizeof *numbers);
    for (int i = 0; i < 1000; i++) {
        alloc(32); /* enough to force the tracking array to grow */
    }

    strcpy(name, "minic");
    numbers[9] = 42; /* memory is zeroed, the last slot is writable */

    printf("%s: setup OK\n", name);

    freeAll(); /* releases name, numbers and the 1000 blocks */
    return 0;
}
