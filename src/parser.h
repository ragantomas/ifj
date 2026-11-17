/**
 * @file parser.h
 * @brief Rozhraní syntaktického analyzátoru pro jazyk IFJ26
 *
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Autori:
 *   - xprocht00 (Tomáš Procházka)
 */

#ifndef PARSER_H
#define PARSER_H

#include "ast.h"
#include "scanner.h"

typedef struct {
    FILE *source;
    Token current;
    int error_code;
} Parser;

// inicializuje strukturu parseru
bool parser_init(Parser *parser, FILE *source);

// uvolní zdroje parseru
void parser_free(Parser *parser);

// spustí syntaktickou analýzu, return (chybový kód), **ast je kořen vytvořeného AST
int parser_funguj(Parser *parser, AstNode **ast);

#endif // PARSER_H