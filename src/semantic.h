/**
 * @file semantic.h
 * @brief Rozhranie pre sémanticky analyzátor
 *
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Autori:
 *   - xragant00 (Tomáš Ragan)
 */

#ifndef SEMANTIC_H
#define SEMANTIC_H

#include "symtable.h"
#include <stdbool.h>

// Zoznam návratovych kódov pre sémantické/ interné chyby
typedef enum {
    SEM_OK = 0,         // Bez chyby
    SEM_ERR_UNDEF = 3,  // Nedefinovaná funkcia/ premenná/ typ, chýbajúca funckia s @main
    SEM_ERR_REDEF = 4,  // Nepovolená redefinícia funkcie, premennej, typu
    SEM_ERR_ARG = 5,    // Nesprávny počet/typ argumentu pri volaní, nepovolené parametre @main
    SEM_ERR_TYPE = 6,   // Typová nekompatibilita/ nemožnosť odvodenia typu
    SEM_ERR_WRITE = 7,  // Pokus o zápis do nemodifikovateľnej premennej/ parametra funkcie
    SEM_ERR_OTHER = 10, // Ostatné sémanticke chyby
    ERR_INTERNAL = 99   // Interná chyba prekládača
} SemanticError;

// Kontext sémantického analyzátora
typedef struct {
    Symtable *symtable;
    ScopeStack *stack;
    DataType current_return_type;
    bool has_main;            // Či sa v programe nachádza funkcia @main
    bool has_explicit_return; // Či ma funkcia v hlavičke zapísaný návratovy typ
    bool has_return;          // Či sa v tele funkcie nachádza return
} SemanticContext;

// PO MERGNUTI DO MAIN NAHRADIŤ #include "AST.H"!!!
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

// Inicializácia kontextu
SemanticError semantic_init(SemanticContext *ctx);

// Uvoľnenie kontextu
void semantic_free(SemanticContext *ctx);

// Registrácia vstavaných funkcií
SemanticError builtins(Symtable *table);

// Kontrola typovej kompatibility
bool semantic_typecheck(DataType target, DataType source);

SemanticError semantic_check_unary(AstOpType op, DataType operand, DataType *result);

SemanticError semantic_check_binary(AstOpType op, DataType left, DataType right, DataType *result);

#endif