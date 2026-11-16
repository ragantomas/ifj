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

// typy uzlů AST
typedef enum {
    NODE_PROGRAM,   // kořen
    NODE_FUND_DEF,  // definice funkce
    NODE_PARAM,     // parametr
    NODE_BLOCK,     // odsazený blok příkazů
    NODE_VAR_DECL,  // definice nové proměnné
    NODE_ASSIGN,    // přiřazení hodnoty do proměnné
    NODE_IF,        // podmínka if
    NODE_WHILE,     // cyklus while
    NODE_RETURN,    // návrat z funkce
    NODE_FUNC_CALL, // volání funkce
    NODE_BIN_OP,    // binární operace
    NODE_UNARY_OP,  // unární operace
    NODE_LITERAL,   // konstanta
    NODE_VAR_REF    // odkaz na proměnnou
} AstNodeType;

// typy operátorů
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