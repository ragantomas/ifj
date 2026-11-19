/**
 * @file semantic.c
 * @brief Implementácia sémantického analyzátora
 *
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Autori:
 *   - xragant00 (Tomáš Ragan)
 */

#include "semantic.h"
#include <stdlib.h>

// Inicializácia kontextu sémantického analyzátora
SemanticError semantic_init(SemanticContext *ctx) {
    if (ctx == NULL) {
        return ERR_INTERNAL;
    }

    ctx->symtable = NULL;
    ctx->stack = NULL;
    ctx->current_return_type = TYPE_UNKNOWN;
    ctx->has_main = false;
    ctx->has_explicit_return = false;
    ctx->has_return = false;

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

// Uvoľnenie kontextu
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

// Registrácia vstavaných funkcií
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

// Overenie typovej kompatibility pri priradení/ iniciálizácii/ volaní funkcie
bool semantic_typecheck(DataType target, DataType source) {
    if (target == TYPE_UNKNOWN || source == TYPE_UNKNOWN || source == TYPE_ANY) {
        return false;
    } else if (target == TYPE_BOOL || source == TYPE_BOOL) {
        return false;
    } else if (target == TYPE_ANY) {
        return true;
    } else if (target == source) {
        return true;
    } else if (target == TYPE_DOUBLE && source == TYPE_INT) {
        return true;
    } else {
        return false;
    }
}

// Kontrola typu unárneho operátora + určenie výsledného typu výrazu
SemanticError semantic_check_unary(AstOpType op, DataType operand, DataType *result) {
    if (result == NULL) {
        return ERR_INTERNAL;
    } else if (op == OP_UNARY_MINUS && (operand == TYPE_INT || operand == TYPE_DOUBLE)) {
        *result = operand;
        return SEM_OK;
    } else {
        *result = TYPE_UNKNOWN;
        return SEM_ERR_TYPE;
    }
}

// Kontrola typu operandov pre binárny operátor + určenie výsledneho typu výrazu
SemanticError semantic_check_binary(AstOpType op, DataType left, DataType right, DataType *result) {
    if (result == NULL) {
        return ERR_INTERNAL;
    }

    *result = TYPE_UNKNOWN;

    if (left == TYPE_UNKNOWN || left == TYPE_ANY || left == TYPE_BOOL) {
        return SEM_ERR_TYPE;
    } else if (right == TYPE_UNKNOWN || right == TYPE_ANY || right == TYPE_BOOL) {
        return SEM_ERR_TYPE;
    }

    switch (op) {
    case OP_ADD:
        if (left == TYPE_INT && right == TYPE_INT) {
            *result = TYPE_INT;
            return SEM_OK;
        } else if (left == TYPE_DOUBLE && right == TYPE_DOUBLE) {
            *result = TYPE_DOUBLE;
            return SEM_OK;
        } else if (left == TYPE_STRING && right == TYPE_STRING) {
            *result = TYPE_STRING;
            return SEM_OK;
        } else if ((left == TYPE_DOUBLE && right == TYPE_INT) ||
                   (left == TYPE_INT && right == TYPE_DOUBLE)) {
            *result = TYPE_DOUBLE;
            return SEM_OK;
        } else {
            return SEM_ERR_TYPE;
        }

    case OP_SUB:
    case OP_MUL:
    case OP_DIV:
        if (left == TYPE_INT && right == TYPE_INT) {
            *result = TYPE_INT;
            return SEM_OK;
        } else if (left == TYPE_DOUBLE && right == TYPE_DOUBLE) {
            *result = TYPE_DOUBLE;
            return SEM_OK;
        } else if ((left == TYPE_DOUBLE && right == TYPE_INT) ||
                   (left == TYPE_INT && right == TYPE_DOUBLE)) {
            *result = TYPE_DOUBLE;
            return SEM_OK;
        } else {
            return SEM_ERR_TYPE;
        }

    case OP_LT:
    case OP_LTE:
    case OP_GT:
    case OP_GTE:
        if ((left == TYPE_DOUBLE && right == TYPE_DOUBLE) ||
            (left == TYPE_STRING && right == TYPE_STRING)) {
            *result = TYPE_BOOL;
            return SEM_OK;
        } else if ((left == TYPE_INT && right == TYPE_DOUBLE) ||
                   (left == TYPE_DOUBLE && right == TYPE_INT)) {
            *result = TYPE_BOOL;
            return SEM_OK;
        } else if (left == TYPE_INT && right == TYPE_INT) {
            *result = TYPE_BOOL;
            return SEM_OK;
        } else {
            return SEM_ERR_TYPE;
        }

    case OP_EQ:
    case OP_NEQ:
        if (left == right) {
            *result = TYPE_BOOL;
            return SEM_OK;
        } else if ((left == TYPE_INT && right == TYPE_DOUBLE) ||
                   (left == TYPE_DOUBLE && right == TYPE_INT)) {
            *result = TYPE_BOOL;
            return SEM_OK;
        } else {
            return SEM_ERR_TYPE;
        }

    default:
        return ERR_INTERNAL;
    }
}