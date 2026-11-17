/**
 * @file ast.c
 * @brief Abstraktní syntaktický strom
 *
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Autori:
 *   - xprocht00 (Tomáš Procházka)
 */

#include "ast.h"
#include <stdlib.h>

AstNode *ast_create_node(AstNodeType type, int line) {
    AstNode *node = calloc(1, sizeof(AstNode));
    if (!node) {
        return NULL;
    }
    node->type = type;
    node->line = line;
    return node;
}

void ast_free(AstNode *node) {
    if (!node) {
        return;
    }

    switch (node->type) {
    case NODE_PROGRAM:
        for (int i = 0; i < node->data.Program.func_count; i++) {
            ast_free(node->data.Program.functions[i]);
        }
        free(node->data.Program.functions);
        break;

    case NODE_FUNC_DEF:
        free(node->data.FuncDef.name);
        for (int i = 0; i < node->data.FuncDef.param_count; i++) {
            ast_free(node->data.FuncDef.params[i]);
        }
        free(node->data.FuncDef.params);
        ast_free(node->data.FuncDef.body);
        break;

    case NODE_BLOCK:
        for (int i = 0; i < node->data.Block.stmts_count; i++) {
            ast_free(node->data.Block.stmts[i]);
        }
        free(node->data.Block.stmts);
        break;

    case NODE_PARAM:
        free(node->data.Param.name);
        break;

    case NODE_VAR_DECL:
        free(node->data.VarDecl.name);
        ast_free(node->data.VarDecl.expr);
        break;

    case NODE_ASSIGN:
        free(node->data.Assign.name);
        ast_free(node->data.Assign.value);
        break;

    case NODE_IF:
        ast_free(node->data.IfStmt.cond);
        ast_free(node->data.IfStmt.then_block);
        ast_free(node->data.IfStmt.else_block);
        break;

    case NODE_WHILE:
        ast_free(node->data.WhileStmt.body);
        ast_free(node->data.WhileStmt.cond);
        break;

    case NODE_RETURN:
        ast_free(node->data.ReturnStmt.expr);
        break;

    case NODE_FUNC_CALL:
        free(node->data.FuncCall.func_name);
        for (int i = 0; i < node->data.FuncCall.arg_count; i++) {
            ast_free(node->data.FuncCall.args[i]);
        }
        free(node->data.FuncCall.args);
        break;

    case NODE_BIN_OP:
        ast_free(node->data.BinOp.left);
        ast_free(node->data.BinOp.right);
        break;

    case NODE_UNARY_OP:
        ast_free(node->data.UnaryOp.operand);
        break;

    case NODE_LITERAL:
        if (node->data.Literal.type == AST_TYPE_STRING) {
            free(node->data.Literal.string_val);
        }
        break;

    case NODE_VAR_REF:
        free(node->data.VarRef.name);
        break;
    }

    free(node);
}
