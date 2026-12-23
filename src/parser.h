/*
 * parser.h - turns tokens into an AST.
 *
 * The grammar (what the parser accepts):
 *
 *   program    = statement* EOF
 *   statement  = "let" NAME "=" expr ";"
 *              | NAME "=" expr ";"
 *              | "print" "(" expr ")" ";"
 *              | "if" "(" expr ")" statement ( "else" statement )?
 *              | "while" "(" expr ")" statement
 *              | "{" statement* "}"
 *
 *   expr       = unary ( BINOP unary )*     -- grouped by precedence
 *   unary      = "-" unary | primary
 *   primary    = NUMBER | NAME | "(" expr ")"
 *
 * Binary operators, from lowest to highest precedence. All of them are
 * left-associative: 1 - 2 - 3 means (1 - 2) - 3.
 *
 *   1:  ==  !=
 *   2:  <  <=  >  >=
 *   3:  +  -
 *   4:  *  /  %
 */
#ifndef MINIC_PARSER_H
#define MINIC_PARSER_H

#include "ast.h"

/* Parse a whole program. Returns its first statement (the rest follow
 * through `next`), or NULL if the program is empty. Calls fail() with a
 * line number on a syntax error. `source` must stay alive while the
 * tree is used. */
Stmt *parseProgram(const char *source);

#endif /* MINIC_PARSER_H */
