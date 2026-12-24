/*
 * ast.c - making and printing AST nodes.
 */
#include "ast.h"

#include <stdio.h>

#include "util.h"

/* ---- Making nodes ------------------------------------------------------- */

/* alloc() returns zeroed memory, so every field not set here starts as
 * 0 or NULL. */
static Expr *newExpr(ExprKind kind, int line) {
    Expr *e = alloc(sizeof *e);
    e->kind = kind;
    e->line = line;
    return e;
}

Expr *newNum(int value, int line) {
    Expr *e = newExpr(EXPR_NUM, line);
    e->as.num = value;
    return e;
}

Expr *newVar(char *name, int line) {
    Expr *e = newExpr(EXPR_VAR, line);
    e->as.var.name = name;
    e->as.var.slot = -1; /* not known until the semantic checker runs */
    return e;
}

Expr *newBinary(TokenType op, Expr *left, Expr *right, int line) {
    Expr *e = newExpr(EXPR_BINARY, line);
    e->as.binary.op = op;
    e->as.binary.left = left;
    e->as.binary.right = right;
    return e;
}

Expr *newNeg(Expr *operand, int line) {
    Expr *e = newExpr(EXPR_NEG, line);
    e->as.operand = operand;
    return e;
}

Stmt *newStmt(StmtKind kind, int line) {
    Stmt *s = alloc(sizeof *s);
    s->kind = kind;
    s->line = line;
    if (kind == STMT_LET || kind == STMT_ASSIGN) {
        s->as.var.slot = -1; /* not known until the semantic checker runs */
    }
    return s;
}

/* ---- Printing ----------------------------------------------------------- */

/* A variable name, plus "#slot" once the checker has given it one. */
static void printName(const char *name, int slot) {
    printf("%s", name);
    if (slot >= 0) {
        printf("#%d", slot);
    }
}

/* Prefix form: the operator first, then its operands, in brackets.
 * The brackets show exactly how the parser grouped things. */
static void printExpr(const Expr *e) {
    switch (e->kind) {
    case EXPR_NUM:
        printf("%d", e->as.num);
        break;
    case EXPR_VAR:
        printName(e->as.var.name, e->as.var.slot);
        break;
    case EXPR_BINARY:
        printf("(%s ", tokenTypeName(e->as.binary.op));
        printExpr(e->as.binary.left);
        printf(" ");
        printExpr(e->as.binary.right);
        printf(")");
        break;
    case EXPR_NEG:
        /* "neg", not "-", so it can't be confused with subtraction. */
        printf("(neg ");
        printExpr(e->as.operand);
        printf(")");
        break;
    }
}

static void indent(int depth) {
    for (int i = 0; i < depth; i++) {
        printf("  ");
    }
}

static void printStmt(const Stmt *s, int depth);

/* Print every statement in a linked list. */
static void printList(const Stmt *s, int depth) {
    for (; s != NULL; s = s->next) {
        printStmt(s, depth);
    }
}

static void printStmt(const Stmt *s, int depth) {
    indent(depth);
    switch (s->kind) {
    case STMT_LET:
        printf("let ");
        printName(s->as.var.name, s->as.var.slot);
        printf(" = ");
        printExpr(s->as.var.value);
        printf("\n");
        break;
    case STMT_ASSIGN:
        printName(s->as.var.name, s->as.var.slot);
        printf(" = ");
        printExpr(s->as.var.value);
        printf("\n");
        break;
    case STMT_PRINT:
        printf("print ");
        printExpr(s->as.print);
        printf("\n");
        break;
    case STMT_IF:
        printf("if ");
        printExpr(s->as.ifStmt.cond);
        printf("\n");
        indent(depth + 1);
        printf("then:\n");
        printStmt(s->as.ifStmt.then, depth + 2);
        if (s->as.ifStmt.otherwise != NULL) {
            indent(depth + 1);
            printf("else:\n");
            printStmt(s->as.ifStmt.otherwise, depth + 2);
        }
        break;
    case STMT_WHILE:
        printf("while ");
        printExpr(s->as.whileStmt.cond);
        printf("\n");
        printStmt(s->as.whileStmt.body, depth + 1);
        break;
    case STMT_BLOCK:
        printf("block%s\n", s->as.block == NULL ? " (empty)" : "");
        printList(s->as.block, depth + 1);
        break;
    }
}

void printProgram(const Stmt *first) {
    printList(first, 0);
}
