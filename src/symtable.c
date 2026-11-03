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