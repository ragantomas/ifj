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
    Token current;
    Token peek;
    bool has_peek;
    int error_code;
} Parser;

// inicializuje strukturu parseru
bool parser_init(Parser *parser, FILE *source);

// uvolní zdroje parseru
void parser_free(Parser *parser);

// spustí syntaktickou analýzu, return (chybový kód), **ast je kořen vytvořeného AST
int parser_funguj(Parser *parser, AstNode **ast);

// posune parser k dalšímu tokenu
bool parser_advance(Parser *parser);

#endif // PARSER_H