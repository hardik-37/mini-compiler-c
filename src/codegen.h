/*
 * codegen.h - turns a checked AST into LLVM IR, as text.
 *
 * The output is a complete .ll file that clang can compile:
 *
 *   minic hello.mc -o hello.ll
 *   clang -Wno-override-module hello.ll -o hello.exe
 *
 * Every variable lives in memory (one `alloca` per slot) and is read
 * with `load` and changed with `store`. This is easy to generate, and
 * LLVM's mem2reg pass (part of clang -O1) turns it into proper SSA
 * registers with phi nodes afterwards.
 */
#ifndef MINIC_CODEGEN_H
#define MINIC_CODEGEN_H

#include <stdio.h> /* FILE */

#include "ast.h"

/* Write the LLVM IR for a program to `out`. The program must already
 * have been through checkProgram(), and `slotCount` is what it returned:
 * every slot field is filled in, and slots are numbered 0..slotCount-1. */
void emitProgram(FILE *out, const Stmt *first, int slotCount);

#endif /* MINIC_CODEGEN_H */
