/*
 * sema.c - the symbol table, scopes, and the variable checks.
 *
 * THE SYMBOL TABLE is a linked list of every variable that is visible
 * right now. New variables go on the FRONT, and lookups search from the
 * front. So the most recent declaration of a name is always found first,
 * which is exactly what shadowing needs.
 *
 * SCOPES use a depth counter. The top level is depth 0, and every block
 * goes one deeper. Each symbol remembers the depth it was declared at.
 * Because new symbols go on the front, the list is always sorted from
 * deepest to shallowest:
 *
 *   let a = 1;            list:  a(0)
 *   {                     depth 1
 *       let b = 2;        list:  b(1) -> a(0)
 *       {                 depth 2
 *           let c = 3;    list:  c(2) -> b(1) -> a(0)
 *       }                 pop c  list:  b(1) -> a(0)
 *   }                     pop b  list:  a(0)
 *
 * Leaving a scope just pops symbols off the front while they are deeper
 * than the new depth.
 */
#include "sema.h"

#include <string.h> /* strcmp */

#include "util.h"

/* ---- Step 1: the symbol table ------------------------------------------- */

typedef struct Symbol Symbol;
struct Symbol {
    const char *name;
    int slot;     /* the variable's slot number */
    int depth;    /* the scope depth it was declared at */
    int line;     /* where it was declared, for "already declared" errors */
    Symbol *next; /* the next (older) visible symbol */
};

typedef struct {
    Symbol *symbols; /* front of the list = most recent declaration */
    int depth;       /* current scope depth; 0 = top level */
    int slotCount;   /* slots handed out so far = the next slot number */
} Checker;

/* Find the visible variable with this name, or NULL if there is none.
 * Searching from the front finds the innermost one first. */
static Symbol *lookup(const Checker *c, const char *name) {
    for (Symbol *s = c->symbols; s != NULL; s = s->next) {
        if (strcmp(s->name, name) == 0) {
            return s;
        }
    }
    return NULL;
}

/* ---- Step 2: scopes ----------------------------------------------------- */

static void beginScope(Checker *c) {
    c->depth++;
}

/* Leave the current scope: forget every variable declared inside it.
 * The popped symbols are not freed one by one; like everything from
 * alloc(), freeAll() releases them at the end. */
static void endScope(Checker *c) {
    c->depth--;
    while (c->symbols != NULL && c->symbols->depth > c->depth) {
        c->symbols = c->symbols->next;
    }
}

/* ---- Steps 3 and 4: declaring, with the duplicate check and a slot ------ */

/* Declare a new variable in the current scope and return its slot. */
static int declare(Checker *c, const char *name, int line) {
    /* Duplicate check: only the CURRENT scope matters. A same-named
     * variable in an outer scope is fine; the new one shadows it.
     * The list is sorted deepest first, so the current scope's symbols
     * are all at the front: stop at the first shallower one. */
    for (Symbol *s = c->symbols; s != NULL && s->depth == c->depth;
         s = s->next) {
        if (strcmp(s->name, name) == 0) {
            fail(line, "'%s' is already declared in this scope (on line %d)",
                 name, s->line);
        }
    }

    Symbol *sym = alloc(sizeof *sym);
    sym->name = name;
    sym->slot = c->slotCount++; /* every declaration gets a NEW slot */
    sym->depth = c->depth;
    sym->line = line;
    sym->next = c->symbols; /* push onto the front */
    c->symbols = sym;
    return sym->slot;
}

/* Find a variable that is being used or assigned, or stop with an error. */
static Symbol *resolve(const Checker *c, const char *name, int line) {
    Symbol *sym = lookup(c, name);
    if (sym == NULL) {
        fail(line, "undeclared variable '%s'", name);
    }
    return sym;
}

/* ---- Walking the tree --------------------------------------------------- */

static void checkExpr(Checker *c, Expr *e) {
    switch (e->kind) {
    case EXPR_NUM:
        break; /* nothing to check */
    case EXPR_VAR:
        e->as.var.slot = resolve(c, e->as.var.name, e->line)->slot;
        break;
    case EXPR_BINARY:
        checkExpr(c, e->as.binary.left);
        checkExpr(c, e->as.binary.right);
        break;
    case EXPR_NEG:
        checkExpr(c, e->as.operand);
        break;
    }
}

static void checkStmt(Checker *c, Stmt *s);

static void checkList(Checker *c, Stmt *s) {
    for (; s != NULL; s = s->next) {
        checkStmt(c, s);
    }
}

/* The body of an if, else or while gets its own scope, even without
 * braces, so in  if (a) let y = 1;  the y does not leak out of the if.
 * A block already makes its own scope, so it isn't wrapped twice. */
static void checkBody(Checker *c, Stmt *body) {
    if (body->kind == STMT_BLOCK) {
        checkStmt(c, body);
        return;
    }
    beginScope(c);
    checkStmt(c, body);
    endScope(c);
}

static void checkStmt(Checker *c, Stmt *s) {
    switch (s->kind) {
    case STMT_LET:
        /* Check the value BEFORE declaring the name. Then in
         *   let x = x + 1;
         * the x on the right means an OUTER x (or is an error if there
         * is none), never the new x that doesn't have a value yet. */
        checkExpr(c, s->as.var.value);
        s->as.var.slot = declare(c, s->as.var.name, s->line);
        break;

    case STMT_ASSIGN:
        /* Assignment changes an existing variable; it never declares. */
        s->as.var.slot = resolve(c, s->as.var.name, s->line)->slot;
        checkExpr(c, s->as.var.value);
        break;

    case STMT_PRINT:
        checkExpr(c, s->as.print);
        break;

    case STMT_IF:
        checkExpr(c, s->as.ifStmt.cond);
        checkBody(c, s->as.ifStmt.then);
        if (s->as.ifStmt.otherwise != NULL) {
            checkBody(c, s->as.ifStmt.otherwise);
        }
        break;

    case STMT_WHILE:
        checkExpr(c, s->as.whileStmt.cond);
        checkBody(c, s->as.whileStmt.body);
        break;

    case STMT_BLOCK:
        beginScope(c);
        checkList(c, s->as.block);
        endScope(c);
        break;
    }
}

int checkProgram(Stmt *first) {
    Checker c = {NULL, 0, 0}; /* empty table, top level, no slots yet */
    checkList(&c, first);
    return c.slotCount;
}
