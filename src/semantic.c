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
#include <string.h>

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
    ctx->program = NULL;
    ctx->func_states = NULL;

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

    if (ctx->func_states != NULL) {
        free(ctx->func_states);
        ctx->func_states = NULL;
    }

    ctx->program = NULL;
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
// AI refaktorizácia (Google Gemini): zjednodušenie vetvenia a zoskupenie operátorov.
// Prompt: "Navrhni refaktorizáciu funkcie semantic_check_binary v C tak, aby sa zoskupili
// operátory s rovnakými typovými pravidlami a kód bol prehľadnejší bez zmeny správania."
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

    case OP_AND:
    case OP_OR:
        return SEM_ERR_TYPE;

    default:
        return ERR_INTERNAL;
    }
}

// Prevod dátoveho typu z AST
static DataType ast_type_to_datatype(AstDataType ast_type) {
    switch (ast_type) {
    case AST_TYPE_INT:
        return TYPE_INT;

    case AST_TYPE_DOUBLE:
        return TYPE_DOUBLE;

    case AST_TYPE_STRING:
        return TYPE_STRING;

    case AST_TYPE_UNIT:
        return TYPE_UNIT;

    case AST_TYPE_BOOL:
        return TYPE_BOOL;

    case AST_TYPE_UNKNOWN:
    default:
        return TYPE_UNKNOWN;
    }
}

// 1. prechod AST
static SemanticError semantic_reg_func(SemanticContext *ctx, AstNode *program) {
    if (ctx == NULL || program == NULL || program->type != NODE_PROGRAM) {
        return ERR_INTERNAL;
    }

    for (int i = 0; i < program->data.Program.func_count; i++) {
        AstNode *func = program->data.Program.functions[i];

        if (func == NULL || func->type != NODE_FUNC_DEF) {
            return ERR_INTERNAL;
        }
        SymtableItem *existing = symtable_search(ctx->symtable, func->data.FuncDef.name);

        if (existing != NULL) {
            return SEM_ERR_REDEF;
        }

        if (func->data.FuncDef.return_type == AST_TYPE_BOOL) {
            return SEM_ERR_TYPE;
        }

        if (func->data.FuncDef.is_main == true) {
            if (ctx->has_main == true) {
                return SEM_ERR_REDEF;
            }
            ctx->has_main = true;

            if (func->data.FuncDef.param_count > 0) {
                return SEM_ERR_ARG;
            }

            if (func->data.FuncDef.return_type != AST_TYPE_UNKNOWN &&
                func->data.FuncDef.return_type != AST_TYPE_UNIT) {
                return SEM_ERR_TYPE;
            }
        }

        SymtableItem *item = symtable_insert(ctx->symtable, func->data.FuncDef.name);

        if (item == NULL) {
            return ERR_INTERNAL;
        }

        item->kind = KIND_FUNCTION;
        item->is_editable = false;
        item->data_type = ast_type_to_datatype(func->data.FuncDef.return_type);
        item->parameter_count = func->data.FuncDef.param_count;

        if (item->parameter_count > 0) {
            item->parameter_types = (DataType *)malloc(item->parameter_count * sizeof(DataType));

            if (item->parameter_types == NULL) {
                return ERR_INTERNAL;
            }
        } else {
            item->parameter_types = NULL;
        }

        for (int j = 0; j < func->data.FuncDef.param_count; j++) {
            AstNode *param = func->data.FuncDef.params[j];

            if (param == NULL || param->type != NODE_PARAM) {
                return ERR_INTERNAL;
            }

            DataType param_type = ast_type_to_datatype(param->data.Param.type);

            if (param_type == TYPE_UNKNOWN || param_type == TYPE_BOOL) {
                return SEM_ERR_TYPE;
            }

            item->parameter_types[j] = param_type;

            for (int k = 0; k < j; k++) {
                AstNode *prev_param = func->data.FuncDef.params[k];
                if (strcmp(param->data.Param.name, prev_param->data.Param.name) == 0) {
                    return SEM_ERR_REDEF;
                }
            }
        }
    }

    if (!ctx->has_main) {
        return SEM_ERR_UNDEF;
    }

    return SEM_OK;
}

// Vyhľadanie indexu funkcie v poli funkcií uzla NODE_PROGRAM podľa jej názvu
static int semantic_find_func_index(AstNode *program, const char *name) {
    if (program == NULL || program->type != NODE_PROGRAM || name == NULL) {
        return -1;
    }

    for (int i = 0; i < program->data.Program.func_count; i++) {
        AstNode *func = program->data.Program.functions[i];

        if (func != NULL && func->type == NODE_FUNC_DEF && func->data.FuncDef.name != NULL &&
            strcmp(func->data.FuncDef.name, name) == 0) {
            return i;
        }
    }

    return -1;
}

static SemanticError semantic_check_func(SemanticContext *ctx, int func_index);

// Rekurzívna kontrola výrazu a určenie jeho výsledného typu do *result
static SemanticError semantic_check_expr(SemanticContext *ctx, AstNode *expr, DataType *result) {
    if (ctx == NULL || expr == NULL || result == NULL) {
        return ERR_INTERNAL;
    }

    *result = TYPE_UNKNOWN;

    switch (expr->type) {
    case NODE_LITERAL: {
        DataType lit_type = ast_type_to_datatype(expr->data.Literal.type);

        if (lit_type == TYPE_UNKNOWN) {
            return ERR_INTERNAL;
        }

        *result = lit_type;
        return SEM_OK;
    }

    case NODE_VAR_REF: {
        SymtableItem *item = scopestack_search_all(ctx->stack, expr->data.VarRef.name);

        if (item == NULL) {
            return SEM_ERR_UNDEF;
        }

        *result = item->data_type;
        return SEM_OK;
    }

    case NODE_UNARY_OP: {
        DataType op_type = TYPE_UNKNOWN;
        SemanticError err = semantic_check_expr(ctx, expr->data.UnaryOp.operand, &op_type);

        if (err != SEM_OK) {
            return err;
        }

        return semantic_check_unary(expr->data.UnaryOp.op, op_type, result);
    }

    case NODE_BIN_OP: {
        DataType left = TYPE_UNKNOWN;
        SemanticError err = semantic_check_expr(ctx, expr->data.BinOp.left, &left);

        if (err != SEM_OK) {
            return err;
        }

        DataType right = TYPE_UNKNOWN;
        err = semantic_check_expr(ctx, expr->data.BinOp.right, &right);

        if (err != SEM_OK) {
            return err;
        }

        return semantic_check_binary(expr->data.BinOp.op, left, right, result);
    }

    case NODE_FUNC_CALL: {
        SymtableItem *item = symtable_search(ctx->symtable, expr->data.FuncCall.func_name);

        if (item == NULL || item->kind != KIND_FUNCTION) {
            return SEM_ERR_UNDEF;
        }

        int arg_count = expr->data.FuncCall.arg_count;
        if (arg_count != item->parameter_count) {
            return SEM_ERR_ARG;
        }

        for (int i = 0; i < arg_count; i++) {
            DataType arg_type = TYPE_UNKNOWN;
            SemanticError err = semantic_check_expr(ctx, expr->data.FuncCall.args[i], &arg_type);

            if (err != SEM_OK) {
                return err;
            }

            if (!semantic_typecheck(item->parameter_types[i], arg_type)) {
                return SEM_ERR_ARG;
            }
        }

        if (item->data_type == TYPE_UNKNOWN) {
            int target_idx = semantic_find_func_index(ctx->program, expr->data.FuncCall.func_name);

            if (target_idx == -1) {
                return ERR_INTERNAL;
            }

            SemanticError err = semantic_check_func(ctx, target_idx);

            if (err != SEM_OK) {
                return err;
            }

            if (item->data_type == TYPE_UNKNOWN) {
                return SEM_ERR_TYPE;
            }
        }

        *result = item->data_type;
        return SEM_OK;
    }

    default:
        return ERR_INTERNAL;
    }
}

static SemanticError semantic_check_stmt(SemanticContext *ctx, AstNode *stmt, DataType *result_type,
                                         bool *always_returns);

// Kontrola bloku príkazov s voliteľným otvorením nového lokálneho rozsahu platnosti
// Do *result_type uloží typ posledného príkazu a do *always_returns či blok vždy končí returnom
// AI refaktorizácia (Google Gemini): zjednotenie uvoľnenia scope pri chybe a pridanie
// prepínača create_scope.
// Prompt: "Pomôž mi refaktorizovať semantic_check_block tak, aby bezpečne uvoľňoval lokálny
// scope pri predčasnom návrate chyby a podporoval voliteľné vytvorenie nového rozsahu."
static SemanticError semantic_check_block(SemanticContext *ctx, AstNode *block,
                                          DataType *result_type, bool *always_returns,
                                          bool create_scope) {
    if (ctx == NULL || block == NULL || block->type != NODE_BLOCK || result_type == NULL ||
        always_returns == NULL) {
        return ERR_INTERNAL;
    }

    if (create_scope == true && scopestack_push(ctx->stack, 431) == false) {
        return ERR_INTERNAL;
    }

    DataType last_type = TYPE_UNIT;
    bool block_returns = false;

    for (int i = 0; i < block->data.Block.stmts_count; i++) {
        bool stmt_returns = false;

        SemanticError err =
            semantic_check_stmt(ctx, block->data.Block.stmts[i], &last_type, &stmt_returns);

        if (err != SEM_OK) {
            if (create_scope == true) {
                scopestack_pop(ctx->stack);
            }
            return err;
        }

        if (stmt_returns == true) {
            block_returns = true;
        }
    }

    if (create_scope == true) {
        scopestack_pop(ctx->stack);
    }

    *result_type = last_type;
    *always_returns = block_returns;

    return SEM_OK;
}

// Kontrola jedného príkazu (deklarácia, priradenie, if, while, return, výraz/volanie)
static SemanticError semantic_check_stmt(SemanticContext *ctx, AstNode *stmt, DataType *result_type,
                                         bool *always_returns) {
    if (stmt == NULL || ctx == NULL || result_type == NULL || always_returns == NULL) {
        return ERR_INTERNAL;
    }

    *result_type = TYPE_UNIT;
    *always_returns = false;

    switch (stmt->type) {
    case NODE_VAR_DECL: {
        if (stmt->data.VarDecl.name == NULL) {
            return ERR_INTERNAL;
        } else if (stmt->data.VarDecl.expr == NULL) {
            return ERR_INTERNAL;
        }

        SymtableItem *existing = scopestack_search_active(ctx->stack, stmt->data.VarDecl.name);

        if (existing != NULL) {
            return SEM_ERR_REDEF;
        }

        DataType expr_type = TYPE_UNKNOWN;
        SemanticError err = semantic_check_expr(ctx, stmt->data.VarDecl.expr, &expr_type);

        if (err != SEM_OK) {
            return err;
        }

        if (expr_type == TYPE_UNKNOWN || expr_type == TYPE_BOOL) {
            return SEM_ERR_TYPE;
        }

        DataType decl_type = ast_type_to_datatype(stmt->data.VarDecl.declared_type);
        DataType final_type = TYPE_UNKNOWN;

        if (decl_type == TYPE_UNKNOWN) {
            final_type = expr_type;
        } else if (decl_type == TYPE_BOOL || semantic_typecheck(decl_type, expr_type) == false) {
            return SEM_ERR_TYPE;
        } else {
            final_type = decl_type;
        }

        SymtableItem *item = scopestack_insert(ctx->stack, stmt->data.VarDecl.name);

        if (item == NULL) {
            return ERR_INTERNAL;
        }

        item->kind = KIND_VARIABLE;
        item->is_editable = stmt->data.VarDecl.is_mutable;
        item->data_type = final_type;

        return SEM_OK;
    }

    case NODE_ASSIGN: {
        SymtableItem *item = scopestack_search_all(ctx->stack, stmt->data.Assign.name);

        if (item == NULL) {
            return SEM_ERR_UNDEF;
        }

        if (item->is_editable == false) {
            return SEM_ERR_WRITE;
        }

        DataType val_type = TYPE_UNKNOWN;
        SemanticError err = semantic_check_expr(ctx, stmt->data.Assign.value, &val_type);

        if (err != SEM_OK) {
            return err;
        }

        if (semantic_typecheck(item->data_type, val_type) == false) {
            return SEM_ERR_TYPE;
        } else {
            return SEM_OK;
        }
    }

    case NODE_IF: {
        DataType cond_type = TYPE_UNKNOWN;
        SemanticError err = semantic_check_expr(ctx, stmt->data.IfStmt.cond, &cond_type);
        DataType then_type = TYPE_UNKNOWN;
        bool then_returns = false;
        DataType else_type = TYPE_UNKNOWN;
        bool else_returns = false;

        if (err != SEM_OK) {
            return err;
        }

        if (cond_type != TYPE_BOOL) {
            return SEM_ERR_TYPE;
        }

        err = semantic_check_block(ctx, stmt->data.IfStmt.then_block, &then_type, &then_returns,
                                   true);

        if (err != SEM_OK) {
            return err;
        }

        if (stmt->data.IfStmt.else_block != NULL) {
            err = semantic_check_block(ctx, stmt->data.IfStmt.else_block, &else_type, &else_returns,
                                       true);
        } else {
            return ERR_INTERNAL;
        }

        if (err != SEM_OK) {
            return err;
        }

        if (then_returns == true && else_returns == true) {
            *always_returns = true;
            *result_type = TYPE_UNKNOWN;
        } else if (then_type == TYPE_UNIT && else_type == TYPE_UNIT) {
            *always_returns = false;
            *result_type = TYPE_UNIT;
        } else {
            *always_returns = false;
            *result_type = TYPE_UNKNOWN;
        }

        return SEM_OK;
    }

    case NODE_WHILE: {
        DataType cond_type = TYPE_UNKNOWN;
        SemanticError err = semantic_check_expr(ctx, stmt->data.WhileStmt.cond, &cond_type);
        DataType body_type = TYPE_UNKNOWN;
        bool body_returns = false;

        if (err != SEM_OK) {
            return err;
        }

        if (cond_type != TYPE_BOOL) {
            return SEM_ERR_TYPE;
        }

        return semantic_check_block(ctx, stmt->data.WhileStmt.body, &body_type, &body_returns,
                                    true);
    }

    case NODE_FUNC_CALL:
    case NODE_BIN_OP:
    case NODE_UNARY_OP:
    case NODE_LITERAL:
    case NODE_VAR_REF: {
        DataType expr_type = TYPE_UNKNOWN;
        SemanticError err = semantic_check_expr(ctx, stmt, &expr_type);

        if (err != SEM_OK) {
            return err;
        }

        if (expr_type == TYPE_BOOL) {
            return SEM_ERR_TYPE;
        } else {
            *result_type = expr_type;
            return SEM_OK;
        }
    }

    case NODE_BLOCK: {
        return semantic_check_block(ctx, stmt, result_type, always_returns, true);
    }

    case NODE_RETURN: {

        if (ctx->has_explicit_return == false) {
            return SEM_ERR_TYPE;
        }

        if (stmt->data.ReturnStmt.expr != NULL) {
            DataType ret_type = TYPE_UNKNOWN;
            SemanticError err = semantic_check_expr(ctx, stmt->data.ReturnStmt.expr, &ret_type);

            if (err != SEM_OK) {
                return err;
            }

            if (ret_type == TYPE_BOOL) {
                return SEM_ERR_TYPE;
            } else if (ctx->current_return_type != TYPE_UNIT &&
                       semantic_typecheck(ctx->current_return_type, ret_type) == false) {
                return SEM_ERR_TYPE;
            } else {
                *result_type = ret_type;
                *always_returns = true;
                return SEM_OK;
            }
        } else {
            if (ctx->current_return_type != TYPE_UNIT) {
                return SEM_ERR_TYPE;
            } else {
                *result_type = TYPE_UNIT;
                *always_returns = true;
                return SEM_OK;
            }
        }
    }

    default:
        return ERR_INTERNAL;
    }
}

// Kontrola tela funkcie: vloženie parametrov do lokálneho scope, kontrola bloku a
// overenie/odvodenie návratového typu
static SemanticError semantic_check_func_body(SemanticContext *ctx, AstNode *func) {
    if (ctx == NULL || func == NULL || func->type != NODE_FUNC_DEF) {
        return ERR_INTERNAL;
    }

    if (func->data.FuncDef.name == NULL || func->data.FuncDef.body == NULL) {
        return ERR_INTERNAL;
    }

    SymtableItem *func_item = symtable_search(ctx->symtable, func->data.FuncDef.name);

    if (func_item == NULL) {
        return ERR_INTERNAL;
    }

    ctx->current_return_type = func_item->data_type;
    ctx->has_explicit_return = func->data.FuncDef.return_type != AST_TYPE_UNKNOWN;

    if (scopestack_push(ctx->stack, 431) == false) {
        return ERR_INTERNAL;
    }

    for (int i = 0; i < func->data.FuncDef.param_count; i++) {
        AstNode *param = func->data.FuncDef.params[i];

        if (param == NULL || param->type != NODE_PARAM || param->data.Param.name == NULL) {
            scopestack_pop(ctx->stack);
            return ERR_INTERNAL;
        }

        SymtableItem *param_item = scopestack_insert(ctx->stack, param->data.Param.name);

        if (param_item == NULL) {
            scopestack_pop(ctx->stack);
            return ERR_INTERNAL;
        }

        param_item->kind = KIND_VARIABLE;
        param_item->is_editable = false;
        param_item->data_type = ast_type_to_datatype(param->data.Param.type);
    }

    DataType body_type = TYPE_UNKNOWN;
    bool body_returns = false;

    SemanticError err =
        semantic_check_block(ctx, func->data.FuncDef.body, &body_type, &body_returns, false);

    scopestack_pop(ctx->stack);

    if (err != SEM_OK) {
        return err;
    }

    if (ctx->has_explicit_return == true) {
        if (ctx->current_return_type != TYPE_UNIT && body_returns == false) {
            if (semantic_typecheck(ctx->current_return_type, body_type) == false) {
                return SEM_ERR_TYPE;
            }
        }
    } else if (body_type == TYPE_UNKNOWN || body_type == TYPE_BOOL) {
        return SEM_ERR_TYPE;
    } else if (func->data.FuncDef.is_main == true && body_type != TYPE_UNIT) {
        return SEM_ERR_TYPE;
    } else {
        func_item->data_type = body_type;
    }

    return SEM_OK;
}

// Kontrola funkcie podľa indexu
// Pred spustením uloží kontext aktuálnej funkcie, aby sa dala bezpečne zavolať aj na vyžiadanie
// AI refaktorizácia (Google Gemini): uloženie a obnova kontextu SemanticContext pri
// rekurzívnom odvodzovaní typu funkcie na vyžiadanie.
// Prompt: "Refaktorizuj funkciu semantic_check_func tak, aby bezpečne uložila a obnovila
// ScopeStack a kontext návratového typu pri kontrole inej funkcie na vyžiadanie."
static SemanticError semantic_check_func(SemanticContext *ctx, int func_index) {
    if (ctx == NULL || ctx->program == NULL || ctx->func_states == NULL ||
        (func_index < 0 || func_index >= ctx->program->data.Program.func_count)) {
        return ERR_INTERNAL;
    }

    if (ctx->func_states[func_index] == FUNC_CHECKED) {
        return SEM_OK;
    }

    if (ctx->func_states[func_index] == FUNC_CHECKING) {
        return SEM_ERR_TYPE;
    }

    ctx->func_states[func_index] = FUNC_CHECKING;

    ScopeStack *saved_stack = ctx->stack;
    DataType saved_ret_type = ctx->current_return_type;
    bool saved_exp_ret = ctx->has_explicit_return;

    ScopeStack local_stack;
    scopestack_init(&local_stack);
    ctx->stack = &local_stack;

    SemanticError err =
        semantic_check_func_body(ctx, ctx->program->data.Program.functions[func_index]);

    scopestack_free(&local_stack);
    ctx->stack = saved_stack;
    ctx->current_return_type = saved_ret_type;
    ctx->has_explicit_return = saved_exp_ret;

    if (err != SEM_OK) {
        return err;
    } else {
        ctx->func_states[func_index] = FUNC_CHECKED;
        return SEM_OK;
    }
}

// 2. prechod AST: inicializácia stavov funkcií a spustenie kontroly tiel všetkých funkcií
static SemanticError semantic_check_functions(SemanticContext *ctx, AstNode *program) {
    if (ctx == NULL || program == NULL || program->type != NODE_PROGRAM) {
        return ERR_INTERNAL;
    }

    ctx->program = program;

    if (ctx->func_states != NULL) {
        free(ctx->func_states);
        ctx->func_states = NULL;
    }

    if (program->data.Program.func_count > 0) {
        ctx->func_states =
            (FuncState *)malloc(program->data.Program.func_count * sizeof(FuncState));

        if (ctx->func_states == NULL) {
            return ERR_INTERNAL;
        }

        for (int i = 0; i < program->data.Program.func_count; i++) {
            ctx->func_states[i] = FUNC_UNCHECKED;
        }
    }

    for (int i = 0; i < program->data.Program.func_count; i++) {
        SemanticError err = semantic_check_func(ctx, i);

        if (err != SEM_OK) {
            return err;
        }
    }

    return SEM_OK;
}

// Spustenie celej dvojprechodovej sémantickej analýzy programu (registrácia hlavičiek + kontrola
// tiel)
SemanticError semantic_analyze(SemanticContext *ctx, AstNode *root) {
    if (ctx == NULL || root == NULL) {
        return ERR_INTERNAL;
    }

    SemanticError err = semantic_reg_func(ctx, root);

    if (err != SEM_OK) {
        return err;
    }

    return semantic_check_functions(ctx, root);
}