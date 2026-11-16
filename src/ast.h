/**
 * @file ast.h
 * @brief Rozhraní pro abstraktní syntaktický strom pre jazyk IFJ26
 *
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Autori:
 *   - xprocht00 (Tomáš Procházka)
 */

#ifndef AST_H
#define AST_H

#include <stdbool.h>

// datove typy
typedef enum {
    AST_TYPE_UNKNOWN,
    AST_TYPE_INT,
    AST_TYPE_DOUBLE,
    AST_TYPE_STRING,
    AST_TYPE_UNIT,
    AST_TYPE_BOOL // dostupný až v rozšíření BOOLTHEN, check soubor jestli implementováno
} AstDataType;

typedef enum {
    NODE_PROGRAM,
    NODE_FUND_DEF,
    NODE_PARAM,
    NODE_BLOCK,
    NODE_VAR_DECL,
    NODE_ASSIGN,
    NODE_IF,
    NODE_WHILE,
    NODE_RETURN,
    NODE_FUNC_CALL,
    NODE_BIN_OP,
    NODE_UNARY_OP,
    NODE_LITERAL,
    NODE_VAR_REF
} AstNodeType;

typedef enum {
    OP_ADD,
    OP_SUB,
    OP_MUL,
    OP_DIV,
    OP_EQ,
    OP_NEQ,
    OP_LT,         // <
    OP_LTE,        // <=
    OP_GT,         // >
    OP_GTE,        // >=
    OP_UNARY_MINUS // unarni
} AstOpType;
#endif // AST_H