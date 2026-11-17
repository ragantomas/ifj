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

SemanticError builtins(Symtable *table) {
    if (table == NULL) {
        return ERR_INTERNAL;
    }

    SymtableItem *item;

    item = symtable_insert(table, "readLine");
    if (item == NULL) {
        return ERR_INTERNAL;
    } else {
        item->kind = KIND_FUNCTION;
        item->is_editable = false;
        item->data_type = TYPE_STRING;
    }

    item = symtable_insert(table, "readInt");
    if (item == NULL) {
        return ERR_INTERNAL;
    } else {
        item->kind = KIND_FUNCTION;
        item->is_editable = false;
        item->data_type = TYPE_INT;
    }

    item = symtable_insert(table, "readDouble");
    if (item == NULL) {
        return ERR_INTERNAL;
    } else {
        item->kind = KIND_FUNCTION;
        item->is_editable = false;
        item->data_type = TYPE_DOUBLE;
    }

    item = symtable_insert(table, "print");
    if (item == NULL) {
        return ERR_INTERNAL;
    } else {
        item->kind = KIND_FUNCTION;
        item->is_editable = false;
        item->data_type = TYPE_UNIT;
        item->parameter_count = 1;
        item->parameter_types = (DataType *)malloc(1 * sizeof(DataType));

        if (item->parameter_types == NULL) {
            return ERR_INTERNAL;
        }

        item->parameter_types[0] = TYPE_ANY;
    }

    item = symtable_insert(table, "toStr");
    if (item == NULL) {
        return ERR_INTERNAL;
    } else {
        item->kind = KIND_FUNCTION;
        item->is_editable = false;
        item->data_type = TYPE_STRING;
        item->parameter_count = 1;
        item->parameter_types = (DataType *)malloc(1 * sizeof(DataType));

        if (item->parameter_types == NULL) {
            return ERR_INTERNAL;
        }

        item->parameter_types[0] = TYPE_ANY;
    }

    item = symtable_insert(table, "toInt");
    if (item == NULL) {
        return ERR_INTERNAL;
    } else {
        item->kind = KIND_FUNCTION;
        item->is_editable = false;
        item->data_type = TYPE_INT;
        item->parameter_count = 1;
        item->parameter_types = (DataType *)malloc(1 * sizeof(DataType));

        if (item->parameter_types == NULL) {
            return ERR_INTERNAL;
        }

        item->parameter_types[0] = TYPE_DOUBLE;
    }

    item = symtable_insert(table, "strLength");
    if (item == NULL) {
        return ERR_INTERNAL;
    } else {
        item->kind = KIND_FUNCTION;
        item->is_editable = false;
        item->data_type = TYPE_INT;
        item->parameter_count = 1;
        item->parameter_types = (DataType *)malloc(1 * sizeof(DataType));

        if (item->parameter_types == NULL) {
            return ERR_INTERNAL;
        }

        item->parameter_types[0] = TYPE_STRING;
    }

    item = symtable_insert(table, "chr");
    if (item == NULL) {
        return ERR_INTERNAL;
    } else {
        item->kind = KIND_FUNCTION;
        item->is_editable = false;
        item->data_type = TYPE_STRING;
        item->parameter_count = 1;
        item->parameter_types = (DataType *)malloc(1 * sizeof(DataType));

        if (item->parameter_types == NULL) {
            return ERR_INTERNAL;
        }

        item->parameter_types[0] = TYPE_INT;
    }

    item = symtable_insert(table, "ord");
    if (item == NULL) {
        return ERR_INTERNAL;
    } else {
        item->kind = KIND_FUNCTION;
        item->is_editable = false;
        item->data_type = TYPE_INT;
        item->parameter_count = 2;
        item->parameter_types = (DataType *)malloc(2 * sizeof(DataType));

        if (item->parameter_types == NULL) {
            return ERR_INTERNAL;
        }

        item->parameter_types[0] = TYPE_STRING;
        item->parameter_types[1] = TYPE_INT;
    }

    item = symtable_insert(table, "substr");
    if (item == NULL) {
        return ERR_INTERNAL;
    } else {
        item->kind = KIND_FUNCTION;
        item->is_editable = false;
        item->data_type = TYPE_STRING;
        item->parameter_count = 3;
        item->parameter_types = (DataType *)malloc(3 * sizeof(DataType));

        if (item->parameter_types == NULL) {
            return ERR_INTERNAL;
        }

        item->parameter_types[0] = TYPE_STRING;
        item->parameter_types[1] = TYPE_INT;
        item->parameter_types[2] = TYPE_INT;
    }

    return SEM_OK;
}