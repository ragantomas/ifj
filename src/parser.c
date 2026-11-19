/**
 * @file parser.c
 * @brief Syntaktický analyzátor pro jazyk IFJ26
 *
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Autori:
 *   - xprocht00 (Tomáš Procházka)
 */

#include "parser.h"
#include <stdio.h>

bool parser_init(Parser *parser, FILE *source) {
    if (!parser || !source)
        return false;
    parser->has_peek = false;
    parser->error_code = 0;

    // inicializace scanneru a načtení prvního tokenu
    scanner_init(source);
    parser->current = get_next_token();
    if (parser->current.type == TOKEN_ERROR) {
        // CHYBA error 1?
        return false;
    }
    return true;
}

void parser_free(Parser *parser) {
    if (!parser)
        return;
    token_free(&parser->current);
    if (parser->has_peek) {
        token_free(&parser->peek);
        parser->has_peek = false;
    }
}