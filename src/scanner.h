/**
 * @file scanner.c
 * @brief Rozhraní lexikálního analyzátoru pro jazyk IFJ26
 *
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Autori:
 *   - xnaumem00 (Mariia Naumenko)
 */
#ifndef SCANNER_H
#define SCANNER_H

#include <stdbool.h>
#include <stdio.h>

// Typy tokenu
typedef enum {
    TOKEN_EOF = 0,

    // Identifikator a literaly
    TOKEN_IDENTIFIER,
    TOKEN_INT_LITERAL,
    TOKEN_DOUBLE_LITERAL,
    TOKEN_STRING_LITERAL,

    // Zakladni klicova slova
    TOKEN_KW_DEF,
    TOKEN_KW_DO,
    TOKEN_KW_DOUBLE,
    TOKEN_KW_ELSE,
    TOKEN_KW_IF,
    TOKEN_KW_IMPORT,
    TOKEN_KW_INT,
    TOKEN_KW_RETURN,
    TOKEN_KW_STRING,
    TOKEN_KW_THEN,
    TOKEN_KW_UNIT,
    TOKEN_KW_VAL,
    TOKEN_KW_VAR,
    TOKEN_KW_WHILE,

    // Klicova slova z rozsireni
    TOKEN_KW_BOOLEAN,
    TOKEN_KW_CASE,
    TOKEN_KW_CLASS,
    TOKEN_KW_EXTENSION,
    TOKEN_KW_FOR,
    TOKEN_KW_LIST,
    TOKEN_KW_MATCH,
    TOKEN_KW_TYPE,
    TOKEN_KW_TO,
    TOKEN_KW_UNTIL,
    TOKEN_KW_BY,
    TOKEN_KW_TRUE,
    TOKEN_KW_FALSE,

    // Operatory
    TOKEN_PLUS,
    TOKEN_MINUS,
    TOKEN_MUL,
    TOKEN_DIV,
    TOKEN_ASSIGN,
    TOKEN_EQ,
    TOKEN_NEQ,
    TOKEN_LT,
    TOKEN_LTE,
    TOKEN_GT,
    TOKEN_GTE,
    TOKEN_NOT,
    TOKEN_AND,
    TOKEN_OR,
    TOKEN_ARROW,
    TOKEN_LEFT_ARROW,
    TOKEN_PIPE,
    TOKEN_PLUS_PLUS,

    // Oddelovace a interpunkce
    TOKEN_LPAREN,
    TOKEN_RPAREN,
    TOKEN_LBRACKET,
    TOKEN_RBRACKET,
    TOKEN_COLON,
    TOKEN_COMMA,
    TOKEN_SEMICOLON,
    TOKEN_DOT,
    TOKEN_AT,
    TOKEN_UNDERSCORE,

    // Odsazeni a konce radku
    TOKEN_NEWLINE,
    TOKEN_INDENT,
    TOKEN_DEDENT,

    TOKEN_ERROR
} TokenType;

// Atribut tokenu nesouci hodnotu
typedef union {
    long long int_val; // cela cisla
    double double_val; // desetinna cisla dle IEEE 754
    char *str_val;     // retezce a identifikatory (dynamicky alokovane)
} TokenAttribute;

// Struktura jednoho nacteneho tokenu
typedef struct {
    TokenType type;
    TokenAttribute attr;
    int line;
} Token;

// Nastaveni vstupniho souboru (default stdin)
void scanner_init(FILE *input);

// Hlavni funkce: vrati dalsi platny token
Token get_next_token(void);

// Uvolneni pameti alokovane v tokenu (pro parser)
void token_free(Token *token);

// Pomocna funkce pro ladici vypisy typu tokenu
const char *token_type_to_string(TokenType type);

#endif // SCANNER_H
