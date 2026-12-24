/*
 * codegen.c - LLVM IR generation.
 *
 * Naming in the generated IR:
 *   %v3    the memory for slot 3 (from an alloca)
 *   %t7    a temporary value; each one is assigned exactly once (SSA)
 *   L4     a label, the start of a basic block
 *
 * Remember that '%' is special in fprintf: to print "%t7" we write
 * "%%t%d". You will see "%%" all over this file.
 */
#include "codegen.h"

#include "util.h"

typedef struct {
    FILE *out;
    int tmp;   /* the last temporary number used (%t1, %t2, ...) */
    int label; /* the last label number used (L1, L2, ...) */
} Gen;

/* A fresh temporary number. Never reused, which is what SSA requires. */
static int newTmp(Gen *g) {
    return ++g->tmp;
}

/* A fresh label number, for the start of a new basic block. */
static int newLabel(Gen *g) {
    return ++g->label;
}

/* ---- Step 5.2: expressions ---------------------------------------------- */

/* Is this operator a comparison? Comparisons give an i1 (true/false) in
 * LLVM, which we widen to an i32 0 or 1 so it can be printed or used in
 * arithmetic like any other value. */
static int isComparison(TokenType op) {
    return op == TOK_EQ || op == TOK_NE || op == TOK_LT || op == TOK_LE ||
           op == TOK_GT || op == TOK_GE;
}

/* The LLVM instruction for each binary operator. The "s" in sdiv, srem,
 * slt etc. means "signed": our numbers can be negative. */
static const char *binaryOp(TokenType op) {
    switch (op) {
    case TOK_PLUS: return "add";
    case TOK_MINUS: return "sub";
    case TOK_STAR: return "mul";
    case TOK_SLASH: return "sdiv";
    case TOK_PERCENT: return "srem";
    case TOK_EQ: return "icmp eq";
    case TOK_NE: return "icmp ne";
    case TOK_LT: return "icmp slt";
    case TOK_LE: return "icmp sle";
    case TOK_GT: return "icmp sgt";
    case TOK_GE: return "icmp sge";
    default:
        fail(0, "internal error: not a binary operator");
    }
}

/* Write the instructions that compute `e`, and return the number of the
 * temporary that holds the result (as an i32). Like printExpr in ast.c,
 * it handles the children first, then the node itself. */
static int genExpr(Gen *g, const Expr *e) {
    switch (e->kind) {
    case EXPR_NUM: {
        /* LLVM has no "copy a constant" instruction, so 0 + value puts
         * the number in a temporary. -O1 removes these. */
        int t = newTmp(g);
        fprintf(g->out, "  %%t%d = add i32 0, %d\n", t, e->as.num);
        return t;
    }
    case EXPR_VAR: {
        int t = newTmp(g);
        fprintf(g->out, "  %%t%d = load i32, ptr %%v%d\n", t,
                e->as.var.slot);
        return t;
    }
    case EXPR_NEG: {
        int a = genExpr(g, e->as.operand);
        int t = newTmp(g);
        fprintf(g->out, "  %%t%d = sub i32 0, %%t%d\n", t, a);
        return t;
    }
    case EXPR_BINARY: {
        int a = genExpr(g, e->as.binary.left);
        int b = genExpr(g, e->as.binary.right);
        TokenType op = e->as.binary.op;
        int t = newTmp(g);
        fprintf(g->out, "  %%t%d = %s i32 %%t%d, %%t%d\n", t, binaryOp(op),
                a, b);
        if (isComparison(op)) {
            /* %t is an i1 here. zext ("zero extend") turns true/false
             * into the i32 1/0 that the rest of the code expects. */
            int w = newTmp(g);
            fprintf(g->out, "  %%t%d = zext i1 %%t%d to i32\n", w, t);
            return w;
        }
        return t;
    }
    }
    fail(e->line, "internal error: unknown expression kind");
}

/* Compute `e` as a condition for a branch: an i1 that is true when the
 * value is not 0. Returns the number of that i1 temporary. */
static int genCond(Gen *g, const Expr *e) {
    int v = genExpr(g, e);
    int c = newTmp(g);
    fprintf(g->out, "  %%t%d = icmp ne i32 %%t%d, 0\n", c, v);
    return c;
}

/* ---- Step 5.3 and stage 6: statements ----------------------------------- */

static void genStmt(Gen *g, const Stmt *s);

static void genList(Gen *g, const Stmt *s) {
    for (; s != NULL; s = s->next) {
        genStmt(g, s);
    }
}

/* Start a new basic block. Every block must END with a terminator (br or
 * ret), so this is only ever called straight after a br. */
static void startBlock(Gen *g, int label) {
    fprintf(g->out, "L%d:\n", label);
}

static void genStmt(Gen *g, const Stmt *s) {
    switch (s->kind) {
    case STMT_LET:
    case STMT_ASSIGN: {
        /* The same code for both. The checker already did the work that
         * makes them different (declaring vs looking up). */
        int v = genExpr(g, s->as.var.value);
        fprintf(g->out, "  store i32 %%t%d, ptr %%v%d\n", v, s->as.var.slot);
        break;
    }

    case STMT_PRINT: {
        int v = genExpr(g, s->as.print);
        int t = newTmp(g); /* printf returns an int; we ignore it */
        fprintf(g->out, "  %%t%d = call i32 (ptr, ...) @printf(ptr @fmt, "
                        "i32 %%t%d)\n", t, v);
        break;
    }

    case STMT_BLOCK:
        genList(g, s->as.block);
        break;

    case STMT_IF: {
        /*   br i1 %cond, label %Lthen, label %Lelse   (or %Lend)
         * Lthen:  ...then...   br label %Lend
         * Lelse:  ...else...   br label %Lend
         * Lend:                                                     */
        int cond = genCond(g, s->as.ifStmt.cond);
        int thenL = newLabel(g);
        int endL = newLabel(g);
        int elseL = s->as.ifStmt.otherwise != NULL ? newLabel(g) : endL;

        fprintf(g->out, "  br i1 %%t%d, label %%L%d, label %%L%d\n", cond,
                thenL, elseL);

        startBlock(g, thenL);
        genStmt(g, s->as.ifStmt.then);
        fprintf(g->out, "  br label %%L%d\n", endL);

        if (s->as.ifStmt.otherwise != NULL) {
            startBlock(g, elseL);
            genStmt(g, s->as.ifStmt.otherwise);
            fprintf(g->out, "  br label %%L%d\n", endL);
        }

        startBlock(g, endL);
        break;
    }

    case STMT_WHILE: {
        /*   br label %Lcond
         * Lcond:  ...cond...  br i1 %c, label %Lbody, label %Lend
         * Lbody:  ...body...  br label %Lcond
         * Lend:                                                     */
        int condL = newLabel(g);
        int bodyL = newLabel(g);
        int endL = newLabel(g);

        /* A block can't just "fall through" into the next label in LLVM:
         * we must jump to the condition block explicitly. */
        fprintf(g->out, "  br label %%L%d\n", condL);

        startBlock(g, condL);
        int cond = genCond(g, s->as.whileStmt.cond);
        fprintf(g->out, "  br i1 %%t%d, label %%L%d, label %%L%d\n", cond,
                bodyL, endL);

        startBlock(g, bodyL);
        genStmt(g, s->as.whileStmt.body);
        fprintf(g->out, "  br label %%L%d\n", condL); /* loop back */

        startBlock(g, endL);
        break;
    }
    }
}

/* ---- Step 5.1: the fixed parts ------------------------------------------ */

void emitProgram(FILE *out, const Stmt *first, int slotCount) {
    Gen g = {out, 0, 0};

    fprintf(out, "; Generated by minic\n\n");

    /* The format string "%d\n" for printf: 4 bytes, "\0A" is the newline
     * and "\00" is the 0 byte that ends a C string. */
    fprintf(out, "@fmt = private constant [4 x i8] c\"%%d\\0A\\00\"\n");
    fprintf(out, "declare i32 @printf(ptr, ...)\n\n");

    fprintf(out, "define i32 @main() {\n");
    fprintf(out, "entry:\n");

    /* One alloca per slot, all in the entry block. An alloca reserves
     * stack space each time it runs, so it must not be inside a loop,
     * and mem2reg only promotes allocas that are in the entry block. */
    for (int i = 0; i < slotCount; i++) {
        fprintf(out, "  %%v%d = alloca i32\n", i);
    }

    genList(&g, first);

    fprintf(out, "  ret i32 0\n");
    fprintf(out, "}\n");
}
