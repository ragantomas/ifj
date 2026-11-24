/**
 * @file expr.c
 * @brief Precedenční analyzátor pro jazyk IFJ26
 *
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Autori:
 *   - xprocht00 (Tomáš Procházka)
 */

#include "expr.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// vrací binární prioritu operace(1 nejnižší, 6 nejvyšší)
static int get_binop_info(TokenType tok_type,AstOpType *out_op){
    switch(tok_type){
        case TOKEN_OR: *out_op = OP_OR; return 1;
        case TOKEN_AND: *out_op = OP_AND; return 2;

        case TOKEN_EQ: *out_op = OP_EQ; return 3;
        case TOKEN_NEQ: *out_op = OP_NEQ; return 3;

        case TOKEN_LT: *out_op = OP_LT; return 4;
        case TOKEN_LTE: *out_op = OP_LTE; return 4;
        case TOKEN_GT: *out_op = OP_GT; return 4;
        case TOKEN_GTE: *out_op = OP_GTE; return 4;

        case TOKEN_PLUS: *out_op = OP_ADD; return 5;
        case TOKEN_MINUS: *out_op = OP_SUB; return 5;

        case TOKEN_MUL: *out_op = OP_MUL; return 6;
        case TOKEN_DIV: *out_op = OP_DIV; return 6;

        default:
            return 0;
    }
}

AstNode *parse_expr(Parser *parser){
    
}