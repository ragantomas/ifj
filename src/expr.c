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

static char *expr_str(const char *s) {
    if (!s) return NULL;
    size_t len = strlen(s) + 1;
    char *copy = (char *)malloc(len);
    if (copy) memcpy(copy, s, len);
    return copy;
}
static AstNode *parse_expr_call(Parser *parser,const char *func_name,int line){
    if(!parser_expect(parser,TOKEN_LPAREN,"Ocekavana '(' pri volani funkce")){
        return NULL;
    }

    AstNode *call = ast_create_node(NODE_FUNC_CALL,line);
    if(!call){
        parser_error(parser,99,"Nedostatek pameti pro NODE_FUNC_CALL");
        return NULL;
    }
    call->data.FuncCall.func_name = expr_str(func_name);
    if(!call->data.FuncCall.func_name){
        ast_free(call);
        parser_error(parser,99,"Nedostatek pameti pro volani funkce");
        return NULL;
    }

    // dokud jsme uvnitř závorek <args>
    if(!parser_check(parser,TOKEN_RPAREN)){
        while(parser->error_code == 0){
            AstNode *arg = parse_expr(parser);
            if(!arg || !ast_fcall_add_arg(call,arg)){
                ast_free(arg);
                ast_free(call);
                return NULL;
            }
            if(parser_check(parser,TOKEN_COMMA)){
                parser_advance(parser);
            } else {
                break;
            }
        }
    }
    // )
    if(!parser_expect(parser,TOKEN_RPAREN,"Ocekavana ')' za argumenty"))
    {
        ast_free(call);
        return NULL;
    }
    return call;
}
AstNode *parse_expr(Parser *parser){
    
}