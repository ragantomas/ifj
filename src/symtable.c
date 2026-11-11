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

            for (int i = 0; i < capacity; i++) {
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
        table->count++;

        return &table->items[insert_index];
    }
}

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

void scopestack_init(ScopeStack *stack) {
    if (stack != NULL) {
        stack->top = NULL;
    }
}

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