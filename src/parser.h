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

// ukazatel na nasledujicí token bez posunití pozice
const Token *parser_peek(Parser *parser);

// zaznamená chybu a vypíše chybové hlášení
void parser_error(Parser *parser, int err_code, const char *msg);

// přeskočí všechny po sobě jdoucí NEWLINES
void parser_skip(Parser *parser);

// kontroluje či TOKEN se rovná očekávanému typu
bool parser_check(const Parser *parser, TokenType expected_type);

// kontroluje TOKEN a posouvá dál
bool parser_expect(Parser *parser, TokenType expected_type, const char *err_msg);
#endif // PARSER_H