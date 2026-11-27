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

#include "ast.h"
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

// Stav sémantickej kontroly funkcie (slúži na detekciu rekurzie pri odvodzovaní návratového typu)
typedef enum { FUNC_UNCHECKED, FUNC_CHECKING, FUNC_CHECKED } FuncState;

// Kontext sémantického analyzátora
typedef struct {
    Symtable *symtable;           // Globálna tabuľka symbolov (vstavané a používateľské funkcie)
    ScopeStack *stack;            // Zásobník rozsahov platnosti lokálnych premenných
    DataType current_return_type; // Očakávaný návratový typ práve kontrolovanej funkcie
    AstNode *program;             // Ukazovateľ na koreň AST programu (NODE_PROGRAM)
    FuncState *func_states;       // Pole stavov kontroly pre jednotlivé funkcie
    bool has_main;                // Či sa v programe nachádza funkcia @main
    bool has_explicit_return;     // Či ma funkcia v hlavičke zapísaný návratovy typ
} SemanticContext;

// Inicializácia kontextu
SemanticError semantic_init(SemanticContext *ctx);

// Uvoľnenie kontextu
void semantic_free(SemanticContext *ctx);

// Registrácia vstavaných funkcií
SemanticError builtins(Symtable *table);

// Kontrola typovej kompatibility
bool semantic_typecheck(DataType target, DataType source);

// Kontrola typu unárneho operátora a určenie výsledného typu výrazu
SemanticError semantic_check_unary(AstOpType op, DataType operand, DataType *result);

// Kontrola typov operandov binárneho operátora a určenie výsledného typu výrazu
SemanticError semantic_check_binary(AstOpType op, DataType left, DataType right, DataType *result);

// Hlavný vstupný bod sémantickej analýzy nad celým AST stromom
SemanticError semantic_analyze(SemanticContext *ctx, AstNode *root);

#endif