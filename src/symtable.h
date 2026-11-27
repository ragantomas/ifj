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

// Stav políčka v hash tabuľke (prázdne, obsadené, zmazané)
typedef enum { STATE_EMPTY, STATE_OCCUPIED, STATE_DELETED } State;

// Druh symbolu v tabuľke (premenná alebo funkcia)
typedef enum { KIND_VARIABLE, KIND_FUNCTION } Kind;

// Dátové typy jazyka IFJ26
typedef enum {
    TYPE_INT,
    TYPE_DOUBLE,
    TYPE_STRING,
    TYPE_BOOL,
    TYPE_UNIT,
    TYPE_ANY,
    TYPE_UNKNOWN
} DataType;

// Štruktúra reprezentujúca jeden symbol v hash tabuľke
typedef struct {
    char *key;          // názov symbolu
    State state;        // stav políčka pre otvorené adresovanie
    Kind kind;          // Premenná/ funkcia
    DataType data_type; // Typ premennej/ návratový typ funkcie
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

// Uzol zásobnika
typedef struct ScopeNode {
    Symtable table;
    struct ScopeNode *next;
} ScopeNode;

// Zásobník
typedef struct {
    ScopeNode *top;
} ScopeStack;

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

// Inicializácia prázdneho zásobniku
void scopestack_init(ScopeStack *stack);

// Vytvorenie novej tabuľky na vrchu
bool scopestack_push(ScopeStack *stack, int capacity);

// Zrušenie tabuľky na vrchu
void scopestack_pop(ScopeStack *stack);

// Uvoľnenie celého zásobniku
void scopestack_free(ScopeStack *stack);

// Vyhľadávanie IBA v aktuálnom bloku na vrchu zásobnika
SymtableItem *scopestack_search_active(ScopeStack *stack, const char *key);

// Vyhľadávanie od vrchného/ aktivného až po koniec
SymtableItem *scopestack_search_all(ScopeStack *stack, const char *key);

// Vloženie symbolu do aktuálneho zásobnika
SymtableItem *scopestack_insert(ScopeStack *stack, const char *key);

#endif