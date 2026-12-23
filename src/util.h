/*
 * util.h - small helpers shared by every part of the compiler.
 *
 *   alloc()   - zeroed memory that is remembered, so it can all be freed later
 *   freeAll() - free everything alloc() ever handed out (arena-style cleanup)
 *   fail()    - report an error, clean up, and exit
 */
#ifndef MINIC_UTIL_H
#define MINIC_UTIL_H

#include <stddef.h> /* size_t */

/* Tell the compiler that fail() never returns, so it does not warn about
 * "missing return" after a call to fail(). C11 spells this _Noreturn;
 * older compilers get the GCC/Clang attribute or nothing at all. */
#if defined(__STDC_VERSION__) && __STDC_VERSION__ >= 201112L
#define NORETURN _Noreturn
#elif defined(__GNUC__) || defined(__clang__)
#define NORETURN __attribute__((noreturn))
#else
#define NORETURN
#endif

/* Allocate n zeroed bytes. Never returns NULL: exits on out-of-memory.
 * The pointer must NOT be passed to free(); use freeAll() instead. */
void *alloc(size_t n);

/* Free every block returned by alloc() so far. Safe to call more than once. */
void freeAll(void);

/* Print "error: line N: <message>" (or "error: <message>" if line <= 0)
 * to stderr, call freeAll(), and exit(1). fmt works like printf. */
NORETURN void fail(int line, const char *fmt, ...);

#endif /* MINIC_UTIL_H */
