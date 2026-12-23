/*
 * lexer.h - turns source text into tokens, one at a time.
 *
 * Example:  let x = 2 + 3;
 * becomes:  LET  IDENT(x)  =  NUM(2)  +  NUM(3)  ;  EOF
 *
 * Usage:
 *   Lexer lx;
 *   lexerInit(&lx, source);
 *   Token t = nextToken(&lx);   // call again for the next token,
 *                               // until t.type == TOK_EOF
 */
#ifndef MINIC_LEXER_H
#define MINIC_LEXER_H

/* Every kind of token the language has. */
typedef enum {
    /* Values and names */
    TOK_NUM,     /* 42          */
    TOK_IDENT,   /* x, count    */

    /* Keywords */
    TOK_LET,     /* let   */
    TOK_PRINT,   /* print */
    TOK_IF,      /* if    */
    TOK_ELSE,    /* else  */
    TOK_WHILE,   /* while */

    /* One-character operators and punctuation */
    TOK_PLUS,    /* +  */
    TOK_MINUS,   /* -  */
    TOK_STAR,    /* *  */
    TOK_SLASH,   /* /  */
    TOK_PERCENT, /* %  */
    TOK_ASSIGN,  /* =  */
    TOK_LT,      /* <  */
    TOK_GT,      /* >  */
    TOK_LPAREN,  /* (  */
    TOK_RPAREN,  /* )  */
    TOK_LBRACE,  /* {  */
    TOK_RBRACE,  /* }  */
    TOK_SEMI,    /* ;  */

    /* Two-character operators */
    TOK_EQ,      /* == */
    TOK_NE,      /* != */
    TOK_LE,      /* <= */
    TOK_GE,      /* >= */

    TOK_EOF      /* end of the source text */
} TokenType;

/* One token. It does not copy its text: `start` points into the source
 * string, and `length` says how many characters belong to the token.
 * So the source string must stay alive while tokens are in use. */
typedef struct {
    TokenType type;
    const char *start;  /* first character of the token in the source */
    int length;         /* number of characters                       */
    int value;          /* the number's value, only for TOK_NUM       */
    int line;           /* line the token is on, for error messages   */
} Token;

/* The lexer's state: where it is in the source, and which line that is. */
typedef struct {
    const char *cur;    /* next character to look at */
    int line;           /* current line number, starting at 1 */
} Lexer;

/* Start lexing `source`, a '\0'-terminated string. */
void lexerInit(Lexer *lx, const char *source);

/* Return the next token. Returns TOK_EOF at the end, and keeps returning
 * TOK_EOF if called again. Calls fail() on a bad character or number. */
Token nextToken(Lexer *lx);

/* Name of a token type for printing, e.g. TOK_LE -> "<=". */
const char *tokenTypeName(TokenType type);

#endif /* MINIC_LEXER_H */
