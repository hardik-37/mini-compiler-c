/*
 * parser.c - a recursive descent parser, with precedence climbing for
 * expressions.
 *
 * "Recursive descent": there is one function per grammar rule in
 * parser.h (parseStatement, parsePrimary, ...), and they call each other,
 * just like the rules refer to each other.
 *
 * The parser looks at ONE token at a time (`cur`) to decide what to do.
 * It never needs to look further ahead or go back.
 */
#include "parser.h"

#include <stdio.h>  /* snprintf */
#include <string.h> /* memcpy */

#include "util.h"

typedef struct {
    Lexer lx;
    Token cur;  /* the token we are looking at, not used up yet */
    Token prev; /* the token we just used up */
} Parser;

/* ---- Moving through the tokens ------------------------------------------ */

static void advance(Parser *p) {
    p->prev = p->cur;
    p->cur = nextToken(&p->lx);
}

static int check(const Parser *p, TokenType type) {
    return p->cur.type == type;
}

/* If the current token has this type, use it up and return 1. */
static int accept(Parser *p, TokenType type) {
    if (check(p, type)) {
        advance(p);
        return 1;
    }
    return 0;
}

/* Describe a token for an error message: "number 5", "name 'x'", "';'". */
static const char *describe(Token t) {
    static char buf[64]; /* static: still valid after we return */
    switch (t.type) {
    case TOK_EOF:
        return "end of file";
    case TOK_NUM:
        snprintf(buf, sizeof buf, "number %d", t.value);
        return buf;
    case TOK_IDENT:
        /* Cut very long names so they fit in buf. */
        snprintf(buf, sizeof buf, "name '%.*s'",
                 t.length > 40 ? 40 : t.length, t.start);
        return buf;
    default:
        snprintf(buf, sizeof buf, "'%s'", tokenTypeName(t.type));
        return buf;
    }
}

/* The current token MUST be `type`: use it up, or stop with an error.
 * The error gives the line of the PREVIOUS token, because that's where
 * the missing thing belongs: in
 *     let x = 5        <- line 1, ';' missing here
 *     print(x);        <- line 2
 * the ';' is missing on line 1, even though we only notice on line 2. */
static void expect(Parser *p, TokenType type, const char *what) {
    if (!accept(p, type)) {
        fail(p->prev.line, "expected %s, found %s", what, describe(p->cur));
    }
}

/* Copy a name token's text into its own '\0'-terminated string, so later
 * stages can use strcmp() and printf("%s") on it. */
static char *copyName(Token t) {
    char *s = alloc((size_t)t.length + 1);
    memcpy(s, t.start, (size_t)t.length);
    return s; /* alloc() zeroed the memory, so s[length] is already '\0' */
}

/* ---- Expressions -------------------------------------------------------- */

/* How tightly a binary operator binds. 0 means "not a binary operator",
 * which is how the loop in parseExpr knows the expression has ended. */
static int precedence(TokenType type) {
    switch (type) {
    case TOK_EQ: case TOK_NE:
        return 1;
    case TOK_LT: case TOK_LE: case TOK_GT: case TOK_GE:
        return 2;
    case TOK_PLUS: case TOK_MINUS:
        return 3;
    case TOK_STAR: case TOK_SLASH: case TOK_PERCENT:
        return 4;
    default:
        return 0;
    }
}

static Expr *parseExpr(Parser *p, int minPrec);

/* primary = NUMBER | NAME | "(" expr ")" */
static Expr *parsePrimary(Parser *p) {
    Token t = p->cur;
    if (accept(p, TOK_NUM)) {
        return newNum(t.value, t.line);
    }
    if (accept(p, TOK_IDENT)) {
        return newVar(copyName(t), t.line);
    }
    if (accept(p, TOK_LPAREN)) {
        /* Inside brackets, start again from the lowest precedence. */
        Expr *e = parseExpr(p, 1);
        expect(p, TOK_RPAREN, "')'");
        return e; /* no node for the brackets: the tree shape says it all */
    }
    fail(t.line, "expected an expression, found %s", describe(t));
}

/* unary = "-" unary | primary
 * Recursion handles "- - x". Unary minus binds tighter than any binary
 * operator: -2 * 3 is (-2) * 3. */
static Expr *parseUnary(Parser *p) {
    Token t = p->cur;
    if (accept(p, TOK_MINUS)) {
        return newNeg(parseUnary(p), t.line);
    }
    return parsePrimary(p);
}

/*
 * Precedence climbing. Parse an expression whose binary operators all
 * have precedence >= minPrec.
 *
 * Walkthrough for  2 + 3 * 4  (called with minPrec = 1):
 *   left = 2
 *   see '+' (prec 3 >= 1): parse the right side with minPrec 4
 *       left = 3
 *       see '*' (prec 4 >= 4): right side with minPrec 5 -> 4
 *       left = (* 3 4)
 *       end of input: return (* 3 4)
 *   left = (+ 2 (* 3 4))
 *
 * Walkthrough for  1 - 2 - 3:
 *   left = 1
 *   see '-' (prec 3): right side with minPrec 4
 *       left = 2
 *       see '-' (prec 3 < 4): stop, return 2
 *   left = (- 1 2)
 *   loop again: see '-' (prec 3 >= 1): right side -> 3
 *   left = (- (- 1 2) 3)          <- left-associative, as it should be
 *
 * The "+ 1" in  parseExpr(p, prec + 1)  is what makes operators
 * left-associative. With  parseExpr(p, prec)  instead, 1 - 2 - 3 would
 * become 1 - (2 - 3), which is wrong.
 */
static Expr *parseExpr(Parser *p, int minPrec) {
    Expr *left = parseUnary(p);

    for (;;) {
        Token op = p->cur;
        int prec = precedence(op.type);
        if (prec == 0 || prec < minPrec) {
            break; /* not an operator, or one that binds too loosely */
        }
        advance(p); /* use up the operator */
        Expr *right = parseExpr(p, prec + 1);
        left = newBinary(op.type, left, right, op.line);
    }
    return left;
}

/* ---- Statements --------------------------------------------------------- */

static Stmt *parseStatement(Parser *p);

/* Parse statements until `}`. Called after the `{` has been used up.
 *
 * The statements are joined into a linked list using a pointer to the
 * last `next` field ("tail"). Writing *tail adds to the end of the list
 * without walking it each time and without a special case for the
 * first statement. */
static Stmt *parseBlock(Parser *p) {
    Token open = p->prev; /* the '{' */
    Stmt *block = newStmt(STMT_BLOCK, open.line);
    Stmt **tail = &block->as.block;

    while (!check(p, TOK_RBRACE)) {
        if (check(p, TOK_EOF)) {
            fail(p->cur.line, "missing '}' for the '{' on line %d",
                 open.line);
        }
        *tail = parseStatement(p);
        tail = &(*tail)->next;
    }
    advance(p); /* use up the '}' */
    return block;
}

/* Parse "( expr )", the condition of an if or while. */
static Expr *parseCondition(Parser *p, const char *keyword) {
    char what[32];
    snprintf(what, sizeof what, "'(' after '%s'", keyword);
    expect(p, TOK_LPAREN, what);
    Expr *cond = parseExpr(p, 1);
    expect(p, TOK_RPAREN, "')' after the condition");
    return cond;
}

static Stmt *parseStatement(Parser *p) {
    Token t = p->cur; /* the first token says which kind of statement */

    /* let NAME = expr ; */
    if (accept(p, TOK_LET)) {
        Token name = p->cur;
        expect(p, TOK_IDENT, "a variable name after 'let'");
        expect(p, TOK_ASSIGN, "'=' after the variable name");
        Stmt *s = newStmt(STMT_LET, t.line);
        s->as.var.name = copyName(name);
        s->as.var.value = parseExpr(p, 1);
        expect(p, TOK_SEMI, "';'");
        return s;
    }

    /* NAME = expr ; */
    if (accept(p, TOK_IDENT)) {
        expect(p, TOK_ASSIGN, "'=' after the name");
        Stmt *s = newStmt(STMT_ASSIGN, t.line);
        s->as.var.name = copyName(t);
        s->as.var.value = parseExpr(p, 1);
        expect(p, TOK_SEMI, "';'");
        return s;
    }

    /* print ( expr ) ; */
    if (accept(p, TOK_PRINT)) {
        expect(p, TOK_LPAREN, "'(' after 'print'");
        Stmt *s = newStmt(STMT_PRINT, t.line);
        s->as.print = parseExpr(p, 1);
        expect(p, TOK_RPAREN, "')'");
        expect(p, TOK_SEMI, "';'");
        return s;
    }

    /* if ( expr ) statement [ else statement ]
     * "Dangling else": in  if (a) if (b) x = 1; else x = 2;  the else
     * belongs to the nearest if (b). That happens automatically: the
     * inner parseStatement call sees the else first and takes it. */
    if (accept(p, TOK_IF)) {
        Stmt *s = newStmt(STMT_IF, t.line);
        s->as.ifStmt.cond = parseCondition(p, "if");
        s->as.ifStmt.then = parseStatement(p);
        if (accept(p, TOK_ELSE)) {
            s->as.ifStmt.otherwise = parseStatement(p);
        }
        return s;
    }

    /* while ( expr ) statement */
    if (accept(p, TOK_WHILE)) {
        Stmt *s = newStmt(STMT_WHILE, t.line);
        s->as.whileStmt.cond = parseCondition(p, "while");
        s->as.whileStmt.body = parseStatement(p);
        return s;
    }

    /* { statement* } */
    if (accept(p, TOK_LBRACE)) {
        return parseBlock(p);
    }

    fail(t.line, "expected a statement, found %s", describe(t));
}

/* ---- The whole program -------------------------------------------------- */

Stmt *parseProgram(const char *source) {
    Parser p;
    lexerInit(&p.lx, source);
    p.cur = nextToken(&p.lx); /* load the first token */
    p.prev = p.cur;           /* so prev is never uninitialised */

    Stmt *first = NULL;
    Stmt **tail = &first; /* same linked-list trick as parseBlock */
    while (!check(&p, TOK_EOF)) {
        *tail = parseStatement(&p);
        tail = &(*tail)->next;
    }
    return first;
}
