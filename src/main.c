/**
* @file main.c
* @brief Hlavný súbor prekládača jazyka IFJ26
*
*  Projekt: Implementace překladače imperativního jazyka IFJ26
* Autor:
* xragant00 (Tomáš Ragan)

 */

#include "ast.h"
#include "codegen.h"
#include "parser.h"
#include "semantic.h"
#include <stdio.h>

int main(void) {
    Parser parser;
    AstNode *ast = NULL;
    SemanticContext sem_ctx;
    Codegen codegen;

    if (parser_init(&parser, stdin) == false) {
        if (parser.current.type == TOKEN_ERROR) {
            fprintf(stderr, "Lexikalna chyba (1)\n");
            parser_free(&parser);
            return 1;
        } else {
            parser_free(&parser);
            fprintf(stderr, "Interna chyba (%d)\n", ERR_INTERNAL);
            return ERR_INTERNAL;
        }
    }

    int parser_err = parser_funguj(&parser, &ast);
    parser_free(&parser);

    if (parser_err != 0) {
        ast_free(ast);
        fprintf(stderr, "Chyba pri syntaktickej analyze (%d)\n", parser_err);
        return parser_err;
    }

    if (ast == NULL) {
        fprintf(stderr, "Interna chyba (%d)\n", ERR_INTERNAL);
        return ERR_INTERNAL;
    }

    SemanticError sem_err = semantic_init(&sem_ctx);

    if (sem_err != SEM_OK) {
        semantic_free(&sem_ctx);
        ast_free(ast);
        fprintf(stderr, "Interna chyba (%d)\n", sem_err);
        return sem_err;
    }

    sem_err = semantic_analyze(&sem_ctx, ast);

    if (sem_err != SEM_OK) {
        ast_free(ast);
        semantic_free(&sem_ctx);
        fprintf(stderr, "Semanticka chyba (%d)\n", sem_err);
        return sem_err;
    }

    codegen_init(&codegen, stdout);

    if (!codegen_generate(&codegen, ast)) {
        semantic_free(&sem_ctx);
        ast_free(ast);
        fprintf(stderr, "Interna chyba (%d)\n", ERR_INTERNAL);
        return ERR_INTERNAL;
    }

    semantic_free(&sem_ctx);
    ast_free(ast);

    return SEM_OK;
}