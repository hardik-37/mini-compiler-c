/*
 * lexer.c - implementation of the lexer declared in lexer.h.
 *
 * The idea: look at the next character and decide what kind of token
 * starts there. Digits start a number, letters start a name, and
 * anything else must be an operator or punctuation (or an error).
 */
#include "lexer.h"

#include <limits.h> /* INT_MAX */
#include <string.h> /* strlen, memcmp */

#include "util.h"

/* ---- Character helpers --------------------------------------------------
 * We write our own instead of using isdigit()/isalpha() from <ctype.h>:
 * those are undefined behaviour for negative char values (bytes >= 128
 * on most platforms), and they change meaning with the C locale. */

static int isDigit(char c) {
    return c >= '0' && c <= '9';
}

/* Letters and '_' can start a name. */
static int isNameStart(char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_';
}

/* After the first character, digits are allowed too: x1, total_2. */
static int isNameChar(char c) {
    return isNameStart(c) || isDigit(c);
}

/* ---- Setup -------------------------------------------------------------- */

void lexerInit(Lexer *lx, const char *source) {
    lx->cur = source;
    lx->line = 1;
}

/* Build a token whose text runs from `start` up to where the lexer is now. */
static Token makeToken(const Lexer *lx, TokenType type, const char *start) {
    Token t;
    t.type = type;
    t.start = start;
    t.length = (int)(lx->cur - start);
    t.value = 0;
    t.line = lx->line;
    return t;
}

/* If the next character is `expected`, eat it and return 1. Otherwise
 * leave it alone and return 0. Used to spot two-character operators. */
static int match(Lexer *lx, char expected) {
    if (*lx->cur == expected) {
        lx->cur++;
        return 1;
    }
    return 0;
}

/* ---- Step 2: whitespace, comments and lines ----------------------------- */

static void skipSpaceAndComments(Lexer *lx) {
    for (;;) {
        char c = *lx->cur;
        if (c == ' ' || c == '\t' || c == '\r') {
            /* '\r' is skipped so Windows line endings (\r\n) work. */
            lx->cur++;
        } else if (c == '\n') {
            lx->line++;
            lx->cur++;
        } else if (c == '/' && lx->cur[1] == '/') {
            /* A comment runs to the end of the line. Stop AT the '\n'
             * (don't eat it) so the branch above still counts the line.
             * lx->cur[1] is safe to read: c is '/', not the final '\0'. */
            while (*lx->cur != '\n' && *lx->cur != '\0') {
                lx->cur++;
            }
        } else {
            return; /* a real token starts here (or the end of input) */
        }
    }
}

/* ---- Step 3: numbers, names and keywords -------------------------------- */

static Token readNumber(Lexer *lx) {
    const char *start = lx->cur;
    long long value = 0; /* wider than int, so the overflow check works */

    while (isDigit(*lx->cur)) {
        value = value * 10 + (*lx->cur - '0');
        if (value > INT_MAX) {
            fail(lx->line, "number too large (the largest is %d)", INT_MAX);
        }
        lx->cur++;
    }

    /* "123abc" is a mistake, not the number 123 followed by the name abc. */
    if (isNameChar(*lx->cur)) {
        fail(lx->line, "invalid number: a letter right after the digits");
    }

    Token t = makeToken(lx, TOK_NUM, start);
    t.value = (int)value;
    return t;
}

/* The keywords. Everything else that looks like a name is an IDENT. */
static const struct {
    const char *word;
    TokenType type;
} KEYWORDS[] = {
    {"let", TOK_LET},
    {"print", TOK_PRINT},
    {"if", TOK_IF},
    {"else", TOK_ELSE},
    {"while", TOK_WHILE},
};

static Token readName(Lexer *lx) {
    const char *start = lx->cur;
    while (isNameChar(*lx->cur)) {
        lx->cur++;
    }
    int length = (int)(lx->cur - start);

    /* Is the name a keyword? Compare length first: "le" must not match
     * "let", and "letter" must not match "let" either. */
    for (size_t i = 0; i < sizeof KEYWORDS / sizeof KEYWORDS[0]; i++) {
        if ((int)strlen(KEYWORDS[i].word) == length &&
            memcmp(start, KEYWORDS[i].word, (size_t)length) == 0) {
            return makeToken(lx, KEYWORDS[i].type, start);
        }
    }
    return makeToken(lx, TOK_IDENT, start);
}

/* ---- Step 4: the main function ------------------------------------------ */

Token nextToken(Lexer *lx) {
    skipSpaceAndComments(lx);

    const char *start = lx->cur;
    char c = *lx->cur;

    /* End of input. We don't move past the '\0', so every later call
     * also returns EOF instead of reading past the end of the string. */
    if (c == '\0') {
        return makeToken(lx, TOK_EOF, start);
    }
    if (isDigit(c)) {
        return readNumber(lx);
    }
    if (isNameStart(c)) {
        return readName(lx);
    }

    lx->cur++; /* eat the operator's first character */
    TokenType type;

    switch (c) {
    case '+': type = TOK_PLUS; break;
    case '-': type = TOK_MINUS; break;
    case '*': type = TOK_STAR; break;
    case '/': type = TOK_SLASH; break; /* "//" was handled as a comment */
    case '%': type = TOK_PERCENT; break;
    case '(': type = TOK_LPAREN; break;
    case ')': type = TOK_RPAREN; break;
    case '{': type = TOK_LBRACE; break;
    case '}': type = TOK_RBRACE; break;
    case ';': type = TOK_SEMI; break;

    /* Two-character operators: check for the second character first,
     * otherwise "==" would come out as two "=" tokens. */
    case '=': type = match(lx, '=') ? TOK_EQ : TOK_ASSIGN; break;
    case '<': type = match(lx, '=') ? TOK_LE : TOK_LT; break;
    case '>': type = match(lx, '=') ? TOK_GE : TOK_GT; break;
    case '!':
        if (!match(lx, '=')) {
            fail(lx->line, "expected '=' after '!'");
        }
        type = TOK_NE;
        break;

    default:
        /* Step 5: anything else is an error. Show printable characters
         * as themselves and other bytes as hex, so the message is
         * readable even for a stray tab-like or non-ASCII byte. */
        if (c >= 32 && c < 127) {
            fail(lx->line, "unexpected character '%c'", c);
        }
        fail(lx->line, "unexpected byte 0x%02X", (unsigned)(unsigned char)c);
    }

    return makeToken(lx, type, start);
}

/* ---- For printing ------------------------------------------------------- */

const char *tokenTypeName(TokenType type) {
    switch (type) {
    case TOK_NUM: return "NUM";
    case TOK_IDENT: return "IDENT";
    case TOK_LET: return "let";
    case TOK_PRINT: return "print";
    case TOK_IF: return "if";
    case TOK_ELSE: return "else";
    case TOK_WHILE: return "while";
    case TOK_PLUS: return "+";
    case TOK_MINUS: return "-";
    case TOK_STAR: return "*";
    case TOK_SLASH: return "/";
    case TOK_PERCENT: return "%";
    case TOK_ASSIGN: return "=";
    case TOK_LT: return "<";
    case TOK_GT: return ">";
    case TOK_LPAREN: return "(";
    case TOK_RPAREN: return ")";
    case TOK_LBRACE: return "{";
    case TOK_RBRACE: return "}";
    case TOK_SEMI: return ";";
    case TOK_EQ: return "==";
    case TOK_NE: return "!=";
    case TOK_LE: return "<=";
    case TOK_GE: return ">=";
    case TOK_EOF: return "EOF";
    }
    return "?"; /* not reached; keeps the compiler happy */
}
