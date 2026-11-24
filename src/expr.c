/**
 * @file expr.c
 * @brief Precedenční analyzátor pro jazyk IFJ26
 *
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Autori:
 *   - xprocht00 (Tomáš Procházka)
 */

#include "expr.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef enum {
    P_MUL_DIV = 0,  // * a /
    P_ADD_SUB,      // + a -
    P_REL,          // relace
    P_EQ_NEQ,       // == !=
    P_AND,          // &&
    P_OR,           // ||
    P_UNARY,        // -u a !
    P_LPAREN,       // (
    P_RPAREN,       // )
    P_COMMA,        // ,
    P_ID_LIT,       // i (identifikator nebo literal)
    P_DOLLAR,       // $ (dno zasobniku / konec vyrazu)
    P_TABLE_SIZE
} PrecSymbol;

typedef enum {
    A_ERR = 0,  // syntaktická chyba
    A_SHIFT,    // <
    A_REDUCE,   // >
    A_EQUAL,    // =
    A_ACCEPT    // JUPI konec
}PrecAction;

// 2D precedenční tabulka - wow
static const PrecAction PREC_TABLE[P_TABLE_SIZE][P_TABLE_SIZE] = {
    /*               * /       + -       rel       == !=     &&        ||        -u !      (         )         ,         i         $     */
    /* * /    */ { A_REDUCE, A_REDUCE, A_REDUCE, A_REDUCE, A_REDUCE, A_REDUCE, A_SHIFT,  A_SHIFT,  A_REDUCE, A_REDUCE, A_SHIFT,  A_REDUCE },
    /* + -    */ { A_SHIFT,  A_REDUCE, A_REDUCE, A_REDUCE, A_REDUCE, A_REDUCE, A_SHIFT,  A_SHIFT,  A_REDUCE, A_REDUCE, A_SHIFT,  A_REDUCE },
    /* rel    */ { A_SHIFT,  A_SHIFT,  A_REDUCE, A_REDUCE, A_REDUCE, A_REDUCE, A_SHIFT,  A_SHIFT,  A_REDUCE, A_REDUCE, A_SHIFT,  A_REDUCE },
    /* == !=  */ { A_SHIFT,  A_SHIFT,  A_SHIFT,  A_REDUCE, A_REDUCE, A_REDUCE, A_SHIFT,  A_SHIFT,  A_REDUCE, A_REDUCE, A_SHIFT,  A_REDUCE },
    /* &&     */ { A_SHIFT,  A_SHIFT,  A_SHIFT,  A_SHIFT,  A_REDUCE, A_REDUCE, A_SHIFT,  A_SHIFT,  A_REDUCE, A_REDUCE, A_SHIFT,  A_REDUCE },
    /* ||     */ { A_SHIFT,  A_SHIFT,  A_SHIFT,  A_SHIFT,  A_SHIFT,  A_REDUCE, A_SHIFT,  A_SHIFT,  A_REDUCE, A_REDUCE, A_SHIFT,  A_REDUCE },
    /* -u !   */ { A_REDUCE, A_REDUCE, A_REDUCE, A_REDUCE, A_REDUCE, A_REDUCE, A_SHIFT,  A_SHIFT,  A_REDUCE, A_REDUCE, A_SHIFT,  A_REDUCE },
    /* (      */ { A_SHIFT,  A_SHIFT,  A_SHIFT,  A_SHIFT,  A_SHIFT,  A_SHIFT,  A_SHIFT,  A_SHIFT,  A_EQUAL,  A_EQUAL,  A_SHIFT,  A_ERR    },
    /* )      */ { A_REDUCE, A_REDUCE, A_REDUCE, A_REDUCE, A_REDUCE, A_REDUCE, A_ERR,    A_ERR,    A_REDUCE, A_REDUCE, A_ERR,    A_REDUCE },
    /* ,      */ { A_SHIFT,  A_SHIFT,  A_SHIFT,  A_SHIFT,  A_SHIFT,  A_SHIFT,  A_SHIFT,  A_SHIFT,  A_EQUAL,  A_EQUAL,  A_SHIFT,  A_ERR    },
    /* i      */ { A_REDUCE, A_REDUCE, A_REDUCE, A_REDUCE, A_REDUCE, A_REDUCE, A_ERR,    A_EQUAL,  A_REDUCE, A_REDUCE, A_ERR,    A_REDUCE },
    /* $      */ { A_SHIFT,  A_SHIFT,  A_SHIFT,  A_SHIFT,  A_SHIFT,  A_SHIFT,  A_SHIFT,  A_SHIFT,  A_ERR,    A_ERR,    A_SHIFT,  A_ACCEPT }
};

// -----ZASOBNIK-----
typedef enum {
    ITEM_TERMINAL,
    ITEM_NONTERM,
    ITEM_HANDLE_START
} StackItemKind;

typedef struct {
    StackItemKind kind;
    PrecSymbol symbol;
    TokenType tok_type;
    int line;
    AstNode *node;
} StackItem;

typedef struct {
    StackItem *items;
    size_t count;
    size_t capacity;
} PrecStack;

// pomocná funkce na kopírovaní názvů
static char *expr_str(const char *s) {
    if (!s) return NULL;
    size_t len = strlen(s) + 1;
    char *copy = (char *)malloc(len);
    if (copy) memcpy(copy, s, len);
    return copy;
}

static bool stack_init(PrecStack *stack){
    stack->capacity = 64;
    stack->count = 0;
    stack->items = (StackItem *)malloc(sizeof(StackItem) * stack->capacity);
    return stack->items != NULL;
}

static void stack_free(PrecStack *stack){
    if(!stack || !stack->items) return;
    for(size_t i = 0; i<stack->count;i++){
        if(stack->items[i].node){
            ast_free(stack->items[i].node);
        }
    }
    free(stack->items);
    stack->items = NULL;
    stack->count = 0;
}

AstNode *parse_expr(Parser *parser){
    
}