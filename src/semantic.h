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
} SemanticContext;

// Inicializácia kontextu
SemanticError semantic_init(SemanticContext *ctx);

// Uvoľnenie kontextu
void semantic_free(SemanticContext *ctx);

// Registrácia vstavaných funkcií
SemanticError builtins(Symtable *table);

#endif