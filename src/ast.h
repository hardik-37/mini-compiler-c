/*
 * ast.h - the Abstract Syntax Tree: the program as a tree of nodes.
 *
 *   print(2 + 3 * 4);   is the tree      PRINT
 *                                          |
 *                                          +
 *                                         / \
 *                                        2   *
 *                                           / \
 *                                          3   4
 *
 * Two kinds of node:
 *   Expr - an expression: something that has a value  (2, x, a + b, -x)
 *   Stmt - a statement:   something that does an action (let, print, if...)
 *
 * Each node has a `kind` saying what it is, and a `union` holding the
 * fields for that kind. Only the union member matching `kind` is used.
 * All nodes come from alloc(), so freeAll() releases the whole tree.
 */
#ifndef MINIC_AST_H
#define MINIC_AST_H

#include "lexer.h" /* TokenType, used for the operator of a binary Expr */

/* ---- Expressions -------------------------------------------------------- */

typedef enum {
    EXPR_NUM,    /* 42      */
    EXPR_VAR,    /* x       */
    EXPR_BINARY, /* a + b   */
    EXPR_NEG     /* -a      */
} ExprKind;

typedef struct Expr Expr;
struct Expr {
    ExprKind kind;
    int line; /* for error messages in later stages */
    union {
        int num;    /* EXPR_NUM: the value         */
        struct {
            char *name;
            int slot; /* set by the semantic checker; -1 until then */
        } var;          /* EXPR_VAR */
        struct {
            TokenType op; /* TOK_PLUS, TOK_LT, TOK_EQ, ... */
            Expr *left;
            Expr *right;
        } binary;       /* EXPR_BINARY */
        Expr *operand;  /* EXPR_NEG: the thing being negated */
    } as;
};

/* ---- Statements --------------------------------------------------------- */

typedef enum {
    STMT_LET,    /* let x = expr;             */
    STMT_ASSIGN, /* x = expr;                 */
    STMT_PRINT,  /* print(expr);              */
    STMT_IF,     /* if (expr) stmt else stmt  */
    STMT_WHILE,  /* while (expr) stmt         */
    STMT_BLOCK   /* { stmt stmt ... }         */
} StmtKind;

typedef struct Stmt Stmt;
struct Stmt {
    StmtKind kind;
    int line;
    /* Statements in a row (a whole program, or the inside of a block)
     * form a linked list through `next`. NULL ends the list. */
    Stmt *next;
    union {
        struct {
            char *name;
            int slot;    /* set by the semantic checker; -1 until then */
            Expr *value;
        } var;           /* STMT_LET and STMT_ASSIGN */
        Expr *print;     /* STMT_PRINT: the value to print */
        struct {
            Expr *cond;
            Stmt *then;
            Stmt *otherwise; /* the else part; NULL if there is no else */
        } ifStmt;        /* STMT_IF */
        struct {
            Expr *cond;
            Stmt *body;
        } whileStmt;     /* STMT_WHILE */
        Stmt *block;     /* STMT_BLOCK: first statement inside, NULL if empty */
    } as;
};

/* ---- Making nodes ------------------------------------------------------- */

Expr *newNum(int value, int line);
Expr *newVar(char *name, int line);
Expr *newBinary(TokenType op, Expr *left, Expr *right, int line);
Expr *newNeg(Expr *operand, int line);

/* A statement of the given kind with every field zeroed (NULL). The
 * parser fills in the fields for that kind. */
Stmt *newStmt(StmtKind kind, int line);

/* ---- Printing ----------------------------------------------------------- */

/* Print a program (a list of statements) as an indented tree.
 * Expressions print in prefix form: 2 + 3 * 4 prints as (+ 2 (* 3 4)),
 * so the grouping the parser chose is visible. Once the semantic checker
 * has run, variables print with their slot: x#0, x#1. */
void printProgram(const Stmt *first);

#endif /* MINIC_AST_H */
