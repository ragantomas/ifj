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
#include <stdlib.h>
#include <string.h>

static AstNode *parse_program(Parser *p);
static AstNode *parse_func_def(Parser *p);
static AstNode *parse_param(Parser *p);
static AstNode *parse_block(Parser *p);
static AstNode *parse_statement(Parser *p);
static AstNode *parse_var_decl(Parser *p);
static AstNode *parse_assign(Parser *p, bool is_mutable);
static AstNode *parse_func_call(Parser *p,const char *func_name, int line);
static AstNode *parse_if_stmt(Parser *p);
static AstNode *parse_while_stmt(Parser *p);
static AstNode *parse_return_stmt(Parser *p);

// pomocná funkce na volání erroru
void parser_error(Parser *parser,int err_code, const char *msg){
    if(!parser) return;
    if(parser->error_code == 0){
        parser->error_code = err_code;
        fprint(stderr,"Error %d, řádek %d: %s (nalezeno %s)\n",err_code,parser->current.line,msg,token_type_to_string(parser->current.type));
    }
}

bool parser_init(Parser *parser, FILE *source) {
    if (!parser || !source)
        return false;
    memset(parser, 0, sizeof(Parser));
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

bool parser_advance(Parser *parser) {
    if (!parser || parser->error_code != 0)
        return false;

    token_free(&parser->current);

    if (parser->has_peek) {
        parser->current = parser->peek;
        parser->has_peek = false;

        if (parser->current.type == TOKEN_ERROR) {
            // CHYBA 1?
            return false;
        }
        return true;
    }

    parser->current = get_next_token();
    if (parser->current.type == TOKEN_ERROR) {
        // CHYBA 1 ?
        return false;
    }
    return true;
}

// načte hodnotu do parser.peek
Token *parser_peek(Parser *parser) {
    if (!parser)
        return NULL;
    if (!parser->has_peek) {
        parser->peek = get_next_token();
        if (parser->peek.type == TOKEN_ERROR) {
            // CHYBA 1 ?
        }
        parser->has_peek = true;
    }
    return &parser->peek;
}

// kontroluje či TOKEN se rovná očekávanému typu
bool parser_check(const Parser *parser, TokenType expected_type) {
    if (!parser) return false;
    return parser->current.type == expected_type;
}

// kontroluje TOKEN a posouvá dál
bool parser_expect(Parser *parser, TokenType expected_type, const char *err_msg) {
    if (!parser || parser->error_code != 0) return false;

    if (parser->current.type == expected_type) {
        return parser_advance(parser);
    }

    parser_error(parser, 2, err_msg ? err_msg : "Neocekavany token");
    return false;
}