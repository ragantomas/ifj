/**
 * @file symtable.h
 * @brief Tabuľka symbolov pre jazyk IFJ26
 *
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Autori:
 *   - xragant00 (Tomáš Ragan)
 */

#ifndef SYMTABLE_H
#define SYMTABLE_H

#include <stdbool.h>

// Stav políčka v hash tabuľke, či je to funkcia alebo premenná, dátové typy jazyka IFJ26
typedef enum { STATE_EMPTY, STATE_OCCUPIED, STATE_DELETED } State;

typedef enum { KIND_VARIABLE, KIND_FUNCTION } Kind;

typedef enum { TYPE_INT, TYPE_DOUBLE, TYPE_STRING, TYPE_BOOL, TYPE_UNIT, TYPE_UNKNOWN } DataType;

// Štruktúra reprezentujúca jeden symbol v hash tabuľke
typedef struct {
    char *key;
    State state;
    Kind kind;
    DataType data_type;
    bool is_editable;
    int parameter_count;
    DataType *parameter_types;
} SymtableItem;

// Hlavná štruktúra hash tabuľky
typedef struct {
    SymtableItem *items;
    int capacity;
    int count;
} Symtable;

// Inicializácia tabuľky symbolov, alokácia pamäte pre pole
bool symtable_init(Symtable *table, int capacity);

// Uvoľnenie alokovanej pamäte
void symtable_free(Symtable *table);

// Vyhľadanie symbolu podľa kľúča key
SymtableItem *symtable_search(Symtable *table, const char *key);

// Vloženie nového symbolu s kľúčom key
SymtableItem *symtable_insert(Symtable *table, const char *key);

// Odstránenie symbolu podľa kľúča key
bool symtable_delete(Symtable *table, const char *key);

#endif