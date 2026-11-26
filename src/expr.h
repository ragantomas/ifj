/**
 * @file expr.h
 * @brief Rozhraní precedenčního analyzátoru pro jazyk IFJ26
 *
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Autori:
 *   - xprocht00 (Tomáš Procházka)
 */

#ifndef EXPR_H
#define EXPR_H

#include "ast.h"
#include "parser.h"

// zpracuje výraz pomocí precedenční analýzy a vytvoří odpovídající AST
AstNode *parse_expr(Parser *parser);

#endif // EXPR_H