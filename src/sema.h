/*
 * sema.h - semantic checks: is every variable used correctly?
 *
 * The parser only checks the SHAPE of the code. This stage walks the
 * tree and checks the MEANING of the names in it:
 *
 *   print(y);              error: 'y' was never declared
 *   let x = 1; let x = 2;  error: 'x' declared twice in the same scope
 *
 * It also gives every declared variable its own numbered slot, written
 * into the tree (the `slot` fields in ast.h). Two different variables
 * that happen to share a name get different slots:
 *
 *   let x = 1;             x#0
 *   { let x = 2; }         x#1   (a new x that hides the outer one)
 *
 * The code generator turns each slot into one place in memory.
 */
#ifndef MINIC_SEMA_H
#define MINIC_SEMA_H

#include "ast.h"

/* Check a whole program and fill in every `slot` field. Returns the
 * number of slots used (slots are numbered 0 .. count-1). Calls fail()
 * with a line number on the first error. */
int checkProgram(Stmt *first);

#endif /* MINIC_SEMA_H */
