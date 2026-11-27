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
    P_MUL_DIV = 0, // * a /
    P_ADD_SUB,     // + a -
    P_REL,         // relace
    P_EQ_NEQ,      // == !=
    P_AND,         // &&
    P_OR,          // ||
    P_UNARY,       // -u a !
    P_LPAREN,      // (
    P_RPAREN,      // )
    P_COMMA,       // ,
    P_ID_LIT,      // i (identifikator nebo literal)
    P_DOLLAR,      // $ (dno zasobniku / konec vyrazu)
    P_TABLE_SIZE
} PrecSymbol;

typedef enum {
    A_ERR = 0, // syntaktická chyba
    A_SHIFT,   // <
    A_REDUCE,  // >
    A_EQUAL,   // =
    A_ACCEPT   // JUPI konec
} PrecAction;

// 2D precedenční tabulka - wow
static const PrecAction PREC_TABLE[P_TABLE_SIZE][P_TABLE_SIZE] = {
    /*               * /       + -       rel       == !=     &&        ||        -u !      ( ) , i
       $     */
    /* * /    */ {A_REDUCE, A_REDUCE, A_REDUCE, A_REDUCE, A_REDUCE, A_REDUCE, A_SHIFT, A_SHIFT,
                  A_REDUCE, A_REDUCE, A_SHIFT, A_REDUCE},
    /* + -    */
    {A_SHIFT, A_REDUCE, A_REDUCE, A_REDUCE, A_REDUCE, A_REDUCE, A_SHIFT, A_SHIFT, A_REDUCE,
     A_REDUCE, A_SHIFT, A_REDUCE},
    /* rel    */
    {A_SHIFT, A_SHIFT, A_ERR, A_REDUCE, A_REDUCE, A_REDUCE, A_SHIFT, A_SHIFT, A_REDUCE, A_REDUCE,
     A_SHIFT, A_REDUCE},
    /* == !=  */
    {A_SHIFT, A_SHIFT, A_SHIFT, A_ERR, A_REDUCE, A_REDUCE, A_SHIFT, A_SHIFT, A_REDUCE, A_REDUCE,
     A_SHIFT, A_REDUCE},
    /* &&     */
    {A_SHIFT, A_SHIFT, A_SHIFT, A_SHIFT, A_REDUCE, A_REDUCE, A_SHIFT, A_SHIFT, A_REDUCE, A_REDUCE,
     A_SHIFT, A_REDUCE},
    /* ||     */
    {A_SHIFT, A_SHIFT, A_SHIFT, A_SHIFT, A_SHIFT, A_REDUCE, A_SHIFT, A_SHIFT, A_REDUCE, A_REDUCE,
     A_SHIFT, A_REDUCE},
    /* -u !   */
    {A_REDUCE, A_REDUCE, A_REDUCE, A_REDUCE, A_REDUCE, A_REDUCE, A_SHIFT, A_SHIFT, A_REDUCE,
     A_REDUCE, A_SHIFT, A_REDUCE},
    /* (      */
    {A_SHIFT, A_SHIFT, A_SHIFT, A_SHIFT, A_SHIFT, A_SHIFT, A_SHIFT, A_SHIFT, A_EQUAL, A_EQUAL,
     A_SHIFT, A_ERR},
    /* )      */
    {A_REDUCE, A_REDUCE, A_REDUCE, A_REDUCE, A_REDUCE, A_REDUCE, A_ERR, A_ERR, A_REDUCE, A_REDUCE,
     A_ERR, A_REDUCE},
    /* ,      */
    {A_SHIFT, A_SHIFT, A_SHIFT, A_SHIFT, A_SHIFT, A_SHIFT, A_SHIFT, A_SHIFT, A_EQUAL, A_EQUAL,
     A_SHIFT, A_ERR},
    /* i      */
    {A_REDUCE, A_REDUCE, A_REDUCE, A_REDUCE, A_REDUCE, A_REDUCE, A_ERR, A_EQUAL, A_REDUCE, A_REDUCE,
     A_ERR, A_REDUCE},
    /* $      */
    {A_SHIFT, A_SHIFT, A_SHIFT, A_SHIFT, A_SHIFT, A_SHIFT, A_SHIFT, A_SHIFT, A_ERR, A_ERR, A_SHIFT,
     A_ACCEPT}};

// -----ZASOBNIK-----
typedef enum { ITEM_TERMINAL, ITEM_NONTERM, ITEM_HANDLE_START } StackItemKind;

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
    if (!s)
        return NULL;
    size_t len = strlen(s) + 1;
    char *copy = (char *)malloc(len);
    if (copy)
        memcpy(copy, s, len);
    return copy;
}

static bool stack_init(PrecStack *stack) {
    stack->capacity = 64;
    stack->count = 0;
    stack->items = (StackItem *)malloc(sizeof(StackItem) * stack->capacity);
    return stack->items != NULL;
}

static void stack_free(PrecStack *stack) {
    if (!stack || !stack->items)
        return;
    for (size_t i = 0; i < stack->count; i++) {
        if (stack->items[i].node) {
            ast_free(stack->items[i].node);
        }
    }
    free(stack->items);
    stack->items = NULL;
    stack->count = 0;
}

static bool stack_push(PrecStack *stack, StackItem item) {
    if (stack->count >= stack->capacity) {
        size_t new_capacity = stack->capacity * 2;
        StackItem *new_items = (StackItem *)realloc(stack->items, sizeof(StackItem) * new_capacity);
        if (!new_items)
            return false;
        stack->items = new_items;
        stack->capacity = new_capacity;
    }
    stack->items[stack->count++] = item;
    return true;
}

static bool stack_insert_handle(PrecStack *stack) {
    size_t term_idx = stack->count;
    for (size_t i = stack->count; i > 0; i--) {
        if (stack->items[i - 1].kind == ITEM_TERMINAL) {
            term_idx = i - 1;
            break;
        }
    }

    if (term_idx == stack->count)
        return false;

    if (stack->count >= stack->capacity) {
        size_t new_capacity = stack->capacity * 2;
        StackItem *new_items = (StackItem *)realloc(stack->items, sizeof(StackItem) * new_capacity);
        if (!new_items)
            return false;
        stack->items = new_items;
        stack->capacity = new_capacity;
    }

    size_t insert_pos = term_idx + 1;
    for (size_t i = stack->count; i > insert_pos; i--) {
        stack->items[i] = stack->items[i - 1];
    }
    memset(&stack->items[insert_pos], 0, sizeof(StackItem));
    stack->items[insert_pos].kind = ITEM_HANDLE_START;
    stack->count++;
    return true;
}

// vrátí nejvyšší terminál na zásobníku
static const StackItem *stack_top_terminal(const PrecStack *stack) {
    for (size_t i = stack->count; i > 0; i--) {
        if (stack->items[i - 1].kind == ITEM_TERMINAL) {
            return &stack->items[i - 1];
        }
    }
    return NULL;
}

static bool stack_top_is_nonterm(const PrecStack *stack) {
    return stack->count > 0 && stack->items[stack->count - 1].kind == ITEM_NONTERM;
}

static PrecSymbol token_to_prec_symbol(const Parser *parser, bool prev_was_expr, int paren_depth) {
    switch (parser->current.type) {
    // * /
    case TOKEN_MUL:
    case TOKEN_DIV:
        return P_MUL_DIV;
    // + -
    case TOKEN_PLUS:
        return P_ADD_SUB;
    case TOKEN_MINUS:
        return prev_was_expr ? P_ADD_SUB : P_UNARY;
    // !
    case TOKEN_NOT:
        return P_UNARY;
    // < <= > >=
    case TOKEN_LT:
    case TOKEN_LTE:
    case TOKEN_GT:
    case TOKEN_GTE:
        return P_REL;
    // == !=
    case TOKEN_EQ:
    case TOKEN_NEQ:
        return P_EQ_NEQ;
    // &&
    case TOKEN_AND:
        return P_AND;
    // ||
    case TOKEN_OR:
        return P_OR;
    // (
    case TOKEN_LPAREN:
        return P_LPAREN;

    // )
    case TOKEN_RPAREN:
        return (paren_depth > 0) ? P_RPAREN : P_DOLLAR;
    // ,
    case TOKEN_COMMA:
        return (paren_depth > 0) ? P_COMMA : P_DOLLAR;
    // literaly ID
    case TOKEN_IDENTIFIER:
    case TOKEN_INT_LITERAL:
    case TOKEN_DOUBLE_LITERAL:
    case TOKEN_STRING_LITERAL:
    case TOKEN_KW_TRUE:
    case TOKEN_KW_FALSE:
        return P_ID_LIT;

    default: // jiný token - ukončuje výraz
        return P_DOLLAR;
    }
}

static AstOpType token_to_binop(TokenType type) {
    switch (type) {
    case TOKEN_PLUS:
        return OP_ADD;
    case TOKEN_MINUS:
        return OP_SUB;
    case TOKEN_MUL:
        return OP_MUL;
    case TOKEN_DIV:
        return OP_DIV;
    case TOKEN_LT:
        return OP_LT;
    case TOKEN_LTE:
        return OP_LTE;
    case TOKEN_GT:
        return OP_GT;
    case TOKEN_GTE:
        return OP_GTE;
    case TOKEN_EQ:
        return OP_EQ;
    case TOKEN_NEQ:
        return OP_NEQ;
    case TOKEN_AND:
        return OP_AND;
    case TOKEN_OR:
        return OP_OR;
    default:
        return OP_ADD;
    }
}

// Vytvori uzel AST pro operand 'i' pri jeho nacteni ze vstupu
static AstNode *create_operand_node(Parser *parser) {
    int line = parser->current.line;
    AstNode *node = NULL;

    switch (parser->current.type) {
    case TOKEN_INT_LITERAL:
        node = ast_create_node(NODE_LITERAL, line);
        if (!node)
            return NULL;
        node->data.Literal.int_val = parser->current.attr.int_val;
        node->data.Literal.type = AST_TYPE_INT;
        return node;

    case TOKEN_DOUBLE_LITERAL:
        node = ast_create_node(NODE_LITERAL, line);
        if (!node)
            return NULL;
        node->data.Literal.double_val = parser->current.attr.double_val;
        node->data.Literal.type = AST_TYPE_DOUBLE;
        return node;

    case TOKEN_STRING_LITERAL:
        node = ast_create_node(NODE_LITERAL, line);
        if (!node)
            return NULL;
        node->data.Literal.type = AST_TYPE_STRING;
        node->data.Literal.string_val = expr_str(parser->current.attr.str_val);
        if (!node->data.Literal.string_val) {
            ast_free(node);
            return NULL;
        }
        return node;

    case TOKEN_KW_TRUE:
    case TOKEN_KW_FALSE:
        node = ast_create_node(NODE_LITERAL, line);
        if (!node)
            return NULL;
        node->data.Literal.type = AST_TYPE_BOOL;
        node->data.Literal.bool_val = (parser->current.type == TOKEN_KW_TRUE);
        return node;

    case TOKEN_IDENTIFIER:
        node = ast_create_node(NODE_VAR_REF, line);
        if (!node)
            return NULL;
        node->data.VarRef.name = expr_str(parser->current.attr.str_val);
        if (!node->data.VarRef.name) {
            ast_free(node);
            return NULL;
        }
        return node;

    default:
        return NULL;
    }
}

// AI refaktorizace (Google Gemini): bezpečné předání vlastnictví podstromů ze zásobníku
// do uzlů AST při redukci handle a uvolnění zbytkových uzlů při chybě.
// Prompt: "Refaktorizuj funkci reduce_handle tak, aby bezpečně uložila data do AST
// a korektně uvolnila alokované uzly při chybě."
static bool reduce_handle(Parser *parser, PrecStack *stack) {
    size_t handle_pos = stack->count;
    for (size_t i = stack->count; i > 0; i--) {
        if (stack->items[i - 1].kind == ITEM_HANDLE_START) {
            handle_pos = i - 1;
            break;
        }
    }

    if (handle_pos == stack->count) {
        parser_error(parser, 2, "Chybna syntaxe vyrazu");
        return false;
    }

    size_t rhs_len = stack->count - (handle_pos + 1);
    StackItem *rhs = &stack->items[handle_pos + 1];
    AstNode *result_node = NULL;

    // pravidlo 1
    if (rhs_len == 1 && rhs[0].kind == ITEM_TERMINAL && rhs[0].symbol == P_ID_LIT) {
        result_node = rhs[0].node;
        rhs[0].node = NULL;
    } else if (rhs_len == 2 && rhs[0].kind == ITEM_TERMINAL && rhs[0].symbol == P_UNARY &&
               rhs[1].kind == ITEM_NONTERM) { // pravidlo 2
        result_node = ast_create_node(NODE_UNARY_OP, rhs[0].line);
        if (!result_node) {
            parser_error(parser, 99, "Nedostatek pameti pro NODE_UNARY_OP");
            return false;
        }
        result_node->data.UnaryOp.op = (rhs[0].tok_type == TOKEN_MINUS) ? OP_UNARY_MINUS : OP_NOT;
        result_node->data.UnaryOp.operand = rhs[1].node;
        rhs[1].node = NULL;
    } else if (rhs_len == 2 && rhs[0].kind == ITEM_TERMINAL &&
               rhs[0].symbol == P_LPAREN && // pravidlo 3
               rhs[1].kind == ITEM_TERMINAL && rhs[1].symbol == P_RPAREN) {
        result_node = ast_create_node(NODE_LITERAL, rhs[0].line);
        if (!result_node) {
            parser_error(parser, 99, "Nedostatek pameti pro NODE_LITERAL");
            return false;
        }
        result_node->data.Literal.type = AST_TYPE_UNIT;
    } else if (rhs_len == 3 && rhs[0].kind == ITEM_TERMINAL &&
               rhs[0].symbol == P_LPAREN && // pravidlo 4
               rhs[1].kind == ITEM_NONTERM && rhs[2].kind == ITEM_TERMINAL &&
               rhs[2].symbol == P_RPAREN) {
        result_node = rhs[1].node;
        rhs[1].node = NULL;
    } else if (rhs_len == 3 && rhs[0].kind == ITEM_NONTERM &&
               rhs[1].kind == ITEM_TERMINAL && // pravidlo 5
               rhs[2].kind == ITEM_NONTERM) {
        result_node = ast_create_node(NODE_BIN_OP, rhs[1].line);
        if (!result_node) {
            parser_error(parser, 99, "Nedostatek pameti pro NODE_BIN_OP");
            return false;
        }
        result_node->data.BinOp.op = token_to_binop(rhs[1].tok_type);
        result_node->data.BinOp.left = rhs[0].node;
        result_node->data.BinOp.right = rhs[2].node;
        rhs[0].node = NULL;
        rhs[2].node = NULL;
    } else if (rhs_len >= 3 && rhs[0].kind == ITEM_TERMINAL &&
               rhs[0].symbol == P_ID_LIT && // pravidlo 6
               rhs[0].tok_type == TOKEN_IDENTIFIER && rhs[1].kind == ITEM_TERMINAL &&
               rhs[1].symbol == P_LPAREN && rhs[rhs_len - 1].kind == ITEM_TERMINAL &&
               rhs[rhs_len - 1].symbol == P_RPAREN) {
        result_node = ast_create_node(NODE_FUNC_CALL, rhs[0].line);
        if (!result_node) {
            parser_error(parser, 99, "Nedostatek pameti pro NODE_FUNC_CALL");
            return false;
        }
        result_node->data.FuncCall.func_name = expr_str(rhs[0].node->data.VarRef.name);
        if (!result_node->data.FuncCall.func_name) {
            ast_free(result_node);
            parser_error(parser, 99, "Nedostatek pameti pro nazev funkce");
            return false;
        }

        if (rhs_len > 3) {
            bool expect_arg = true;
            for (size_t k = 2; k < rhs_len - 1; k++) {
                if (expect_arg) {
                    if (rhs[k].kind != ITEM_NONTERM) {
                        ast_free(result_node);
                        parser_error(parser, 2, "Ocekavan argument funkce");
                        return false;
                    }
                    if (!ast_fcall_add_arg(result_node, rhs[k].node)) {
                        ast_free(result_node);
                        parser_error(parser, 99, "Nedostatek pameti pro argument funkce");
                        return false;
                    }
                    rhs[k].node = NULL;
                    expect_arg = false;
                } else {
                    if (rhs[k].kind != ITEM_TERMINAL || rhs[k].symbol != P_COMMA) {
                        ast_free(result_node);
                        parser_error(parser, 2, "Ocekavane carka ',' mezi argumenty funkce");
                        return false;
                    }
                    expect_arg = true;
                }
            }
            if (expect_arg) { // ',' NEWLINE ')'
                if (rhs[rhs_len - 1].line == rhs[rhs_len - 2].line) {
                    ast_free(result_node);
                    parser_error(parser, 2,
                                 "Koncova carka neni povolena na stejnem radku jako ')'");
                    return false;
                }
            }
        }
    } else {
        parser_error(parser, 2, "Neplatna kombinace operatoru a operandu ve vyrazu");
        return false;
    }
    for (size_t i = handle_pos + 1; i < stack->count; i++) {
        if (stack->items[i].node) {
            ast_free(stack->items[i].node);
            stack->items[i].node = NULL;
        }
    }

    stack->count = handle_pos;
    StackItem nonterm = {.kind = ITEM_NONTERM,
                         .symbol = P_DOLLAR,
                         .tok_type = TOKEN_EOF,
                         .line = result_node->line,
                         .node = result_node};
    if (!stack_push(stack, nonterm)) {
        ast_free(result_node);
        parser_error(parser, 99, "Nedostatek pameti pro stack");
        return false;
    }
    return true;
}

AstNode *parse_expr(Parser *parser) {
    if (!parser || parser->error_code != 0)
        return NULL;

    PrecStack stack;
    if (!stack_init(&stack)) {
        parser_error(parser, 99, "Nedostatek pameti pro inicializaci precedencniho zasobniku");
        return NULL;
    }

    // Na dno zasobniku vlozime zarazku '$'
    StackItem bottom = {.kind = ITEM_TERMINAL,
                        .symbol = P_DOLLAR,
                        .tok_type = TOKEN_EOF,
                        .line = parser->current.line,
                        .node = NULL};
    stack_push(&stack, bottom);

    int paren_depth = 0;
    bool prev_was_expr = false; // rozliseni binarniho '-' od unarniho '-u'

    while (parser->error_code == 0) {
        const StackItem *top_term = stack_top_terminal(&stack);
        if (!top_term) {
            parser_error(parser, 99, "Vnitrni chyba precedencniho zasobniku");
            stack_free(&stack);
            return NULL;
        }

        PrecSymbol in_sym = token_to_prec_symbol(parser, prev_was_expr, paren_depth);
        PrecAction action = PREC_TABLE[top_term->symbol][in_sym];

        // zakaz volani literalu jako funkce
        if (top_term->symbol == P_ID_LIT && in_sym == P_LPAREN &&
            top_term->tok_type != TOKEN_IDENTIFIER) {
            action = A_ERR;
        }

        if (action == A_ACCEPT) {
            // Na zasobniku musi byt prave '$ E'
            if (stack.count == 2 && stack.items[1].kind == ITEM_NONTERM) {
                AstNode *expr_root = stack.items[1].node;
                stack.items[1].node = NULL;
                stack_free(&stack);
                return expr_root;
            }
            parser_error(parser, 2, "Prazdny nebo neuplny vyraz");
            stack_free(&stack);
            return NULL;
        }

        if (action == A_SHIFT || action == A_EQUAL) {
            if (action == A_SHIFT) {
                if (!stack_insert_handle(&stack)) {
                    parser_error(parser, 99, "Nedostatek pameti pro znacku handle '<'");
                    stack_free(&stack);
                    return NULL;
                }
            }

            StackItem term_item = {.kind = ITEM_TERMINAL,
                                   .symbol = in_sym,
                                   .tok_type = parser->current.type,
                                   .line = parser->current.line,
                                   .node = NULL};

            if (in_sym == P_ID_LIT) {
                term_item.node = create_operand_node(parser);
                if (!term_item.node) {
                    parser_error(parser, 99, "Nedostatek pameti pro operand vyrazu");
                    stack_free(&stack);
                    return NULL;
                }
            }

            if (!stack_push(&stack, term_item)) {
                if (term_item.node)
                    ast_free(term_item.node);
                parser_error(parser, 99, "Nedostatek pameti pri vkladani na zasobnik");
                stack_free(&stack);
                return NULL;
            }

            if (in_sym == P_LPAREN) {
                paren_depth++;
                prev_was_expr = false;
            } else if (in_sym == P_RPAREN) {
                paren_depth--;
                prev_was_expr = true;
            } else if (in_sym == P_ID_LIT) {
                prev_was_expr = true;
            } else {
                prev_was_expr = false;
            }

            parser_advance(parser);

        } else if (action == A_REDUCE) {
            if (!reduce_handle(parser, &stack)) {
                stack_free(&stack);
                return NULL;
            }
            prev_was_expr = stack_top_is_nonterm(&stack);

        } else {
            parser_error(parser, 2, "Syntakticka chyba ve vyrazu");
            stack_free(&stack);
            return NULL;
        }
    }

    stack_free(&stack);
    return NULL;
}