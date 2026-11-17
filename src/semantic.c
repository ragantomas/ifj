/**
 * @file semantic.c
 * @brief Rozhranie pre sémanticky analyzátor
 *
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Autori:
 *   - xragant00 (Tomáš Ragan)
 */

#include "semantic.h"
#include <stdlib.h>

SemanticError semantic_init(SemanticContext *ctx) {
    if (ctx == NULL) {
        return ERR_INTERNAL;
    }

    ctx->symtable = NULL;
    ctx->stack = NULL;
    ctx->current_return_type = TYPE_UNKNOWN;

    ctx->symtable = (Symtable *)malloc(sizeof(Symtable));

    if (ctx->symtable == NULL) {
        return ERR_INTERNAL;
    }

    if (symtable_init(ctx->symtable, 431) == false) {
        free(ctx->symtable);
        ctx->symtable = NULL;

        return ERR_INTERNAL;
    }

    ctx->stack = (ScopeStack *)malloc(sizeof(ScopeStack));

    if (ctx->stack == NULL) {
        semantic_free(ctx);

        return ERR_INTERNAL;
    }

    scopestack_init(ctx->stack);

    SemanticError err = builtins(ctx->symtable);

    if (err != SEM_OK) {
        semantic_free(ctx);

        return err;
    }

    return SEM_OK;
}

void semantic_free(SemanticContext *ctx) {
    if (ctx == NULL) {
        return;
    }

    if (ctx->symtable != NULL) {
        symtable_free(ctx->symtable);
        free(ctx->symtable);
        ctx->symtable = NULL;
    }

    if (ctx->stack != NULL) {
        scopestack_free(ctx->stack);
        free(ctx->stack);
        ctx->stack = NULL;
    }
}