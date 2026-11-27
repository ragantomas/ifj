/**
 * @file symtable.c
 * @brief Tabuľka symbolov pre jazyk IFJ26
 *
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Autori:
 *   - xragant00 (Tomáš Ragan)
 */

#include "symtable.h"
#include <stdlib.h>
#include <string.h>

// Výpočet indexu v hash tabuľke pomocou algoritmu DJB2 (počiatočná hodnota 5381, násobenie 33)
static int symtable_hash(const char *key, int capacity) {
    unsigned long hash = 5381;
    int c;

    while ((c = (unsigned char)*key++)) {
        hash = ((hash << 5) + hash) + c;
    }

    return (int)(hash % (unsigned long)capacity);
}

// Inicializácia hashtable + alokácia poľa zadanej veľkosti
bool symtable_init(Symtable *table, int capacity) {
    if (table == NULL || capacity <= 0) {
        return false;
    } else {
        table->items = (SymtableItem *)malloc(capacity * sizeof(SymtableItem));

        if (table->items == NULL) {
            return false;
        } else {
            table->capacity = capacity;
            table->count = 0;

            for (int i = 0; i < capacity; i++) {
                table->items[i].state = STATE_EMPTY;
                table->items[i].key = NULL;
                table->items[i].parameter_types = NULL;
                table->items[i].parameter_count = 0;
                table->items[i].kind = KIND_VARIABLE;
                table->items[i].data_type = TYPE_UNKNOWN;
                table->items[i].is_editable = false;
            }

            return true;
        }
    }
}

// Uvoľnenie všetkých kľúčov, parametrov a poľa tabuľky
void symtable_free(Symtable *table) {
    if (table == NULL || table->items == NULL) {
        return;
    } else {
        for (int i = 0; i < table->capacity; i++) {
            if (table->items[i].key != NULL) {
                free(table->items[i].key);
            }

            if (table->items[i].parameter_types != NULL) {
                free(table->items[i].parameter_types);
            }
        }

        free(table->items);
        table->items = NULL;
        table->capacity = 0;
        table->count = 0;
    }
}

// Vyhľadávanie položky lineárnym skúmaním (STATE_DELETED sa preskakuje, STATE_EMPTY hľadanie
// ukončí)
SymtableItem *symtable_search(Symtable *table, const char *key) {
    if (table == NULL || table->items == NULL || key == NULL) {
        return NULL;
    }

    int hash = symtable_hash(key, table->capacity);

    for (int i = 0; i < table->capacity; i++) {
        int index = (hash + i) % table->capacity;

        if (table->items[index].state == STATE_EMPTY) {
            return NULL;
        }

        if (table->items[index].state == STATE_OCCUPIED) {
            if (strcmp(table->items[index].key, key) == 0) {
                return &table->items[index];
            }
        }
    }

    return NULL;
}

// Vloženie nového symbolu alebo vrátenie existujúceho pri zhode kľúča
// Prvý nájdený STATE_DELETED slot sa zapamätá, ale hľadanie pokračuje po STATE_EMPTY kvôli
// duplicitám
SymtableItem *symtable_insert(Symtable *table, const char *key) {
    if (table == NULL || table->items == NULL || key == NULL) {
        return NULL;
    } else {
        int hash = symtable_hash(key, table->capacity);
        int insert_index = -1;

        for (int i = 0; i < table->capacity; i++) {
            int index = (hash + i) % table->capacity;

            if (table->items[index].state == STATE_OCCUPIED) {
                if (strcmp(table->items[index].key, key) == 0) {
                    return &table->items[index];
                }
            } else if (table->items[index].state == STATE_DELETED) {
                if (insert_index == -1) {
                    insert_index = index;
                }
            } else {
                if (insert_index == -1) {
                    insert_index = index;
                }
                break;
            }
        }

        if (insert_index == -1) {
            return NULL;
        }

        table->items[insert_index].key = (char *)malloc(strlen(key) + 1);

        if (table->items[insert_index].key == NULL) {
            return NULL;
        }

        strcpy(table->items[insert_index].key, key);

        table->items[insert_index].state = STATE_OCCUPIED;
        table->items[insert_index].parameter_types = NULL;
        table->items[insert_index].parameter_count = 0;
        table->items[insert_index].kind = KIND_VARIABLE;
        table->items[insert_index].data_type = TYPE_UNKNOWN;
        table->items[insert_index].is_editable = false;
        table->count++;

        return &table->items[insert_index];
    }
}

// Odstránenie symbolu podľa kľúča (+ nastavenie STATE_DELETED)
bool symtable_delete(Symtable *table, const char *key) {
    SymtableItem *item = symtable_search(table, key);

    if (item == NULL) {
        return false;
    }

    free(item->key);
    item->key = NULL;

    if (item->parameter_types != NULL) {
        free(item->parameter_types);
        item->parameter_types = NULL;
        item->parameter_count = 0;
    }

    item->state = STATE_DELETED;
    table->count--;

    return true;
}

// Inicializácia prázdneho zásobníka
void scopestack_init(ScopeStack *stack) {
    if (stack != NULL) {
        stack->top = NULL;
    }
}

// Vytvorenie novej tabuľky na vrchu zásobnika
bool scopestack_push(ScopeStack *stack, int capacity) {
    if (stack != NULL && capacity > 0) {
        ScopeNode *new_node = (ScopeNode *)malloc(sizeof(ScopeNode));

        if (new_node == NULL) {
            return false;
        }

        if (symtable_init(&new_node->table, capacity) == false) {
            free(new_node);
            return false;
        } else {
            new_node->next = stack->top;
            stack->top = new_node;
            return true;
        }
    } else {
        return false;
    }
}

// Odstránenie a uvoľnenie najvrchnejšej tabuľky
void scopestack_pop(ScopeStack *stack) {
    if (stack == NULL || stack->top == NULL) {
        return;
    } else {
        ScopeNode *temp = stack->top;
        stack->top = temp->next;
        symtable_free(&temp->table);
        free(temp);
    }
}

// Postupné vyprázdnenie a uvolneine celého zásobnika tabuľky
void scopestack_free(ScopeStack *stack) {
    if (stack == NULL) {
        return;
    } else {
        while (stack->top != NULL) {
            scopestack_pop(stack);
        }
    }
}

// Vyhľadávanie symbolu iba v tabuľke na vrchu zásobnika
SymtableItem *scopestack_search_active(ScopeStack *stack, const char *key) {
    if (stack == NULL || stack->top == NULL || key == NULL) {
        return NULL;
    } else {
        return symtable_search(&stack->top->table, key);
    }
}

// Vyhľadávanie symbolu od najvrchnejšej (aktívnej) tabuľky až po úplny koniec zásobnika
SymtableItem *scopestack_search_all(ScopeStack *stack, const char *key) {
    if (stack == NULL || key == NULL) {
        return NULL;
    } else {
        ScopeNode *current = stack->top;

        while (current != NULL) {
            SymtableItem *item = symtable_search(&current->table, key);

            if (item != NULL) {
                return item;
            } else {
                current = current->next;
            }
        }

        return NULL;
    }
}

// Vloženie symbolu do aktuálnej tabuľky
SymtableItem *scopestack_insert(ScopeStack *stack, const char *key) {
    if (stack == NULL || stack->top == NULL || key == NULL) {
        return NULL;
    } else {
        return symtable_insert(&stack->top->table, key);
    }
}