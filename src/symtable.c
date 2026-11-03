#include "symtable.h"
#include <stdlib.h>
#include <string.h>

int symtable_hash(const char *key, int capacity) {
    unsigned long hash = 5381;
    int c;

    while ((c = *key++)) {
        hash = ((hash << 5) + hash) + c;
    }

    return (int)(hash % (unsigned long)capacity);
}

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

            for (size_t i = 0; i < capacity; i++) {
                table->items[i].state = STATE_EMPTY;
                table->items[i].key = NULL;
                table->items[i].parameter_types = NULL;
                table->items[i].parameter_count = 0;
            }

            return true;
        }
    }
}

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