/**
 * @file scanner.h
 * @brief Rozhraní lexikálního analyzátoru pro jazyk IFJ26
 *
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Autoři:
 *   - xnaumem00 (Mariia Naumenko)
 */
#ifndef SCANNER_H
#define SCANNER_H

#include <stdbool.h>

typedef enum {
    TOKEN_EOF,              // Konec souboru
    TOKEN_IDENTIFIER,       // Identifikátor
    TOKEN_INT_LITERAL,      // Celé číslo
    TOKEN_DOUBLE_LITERAL,   // Desetinné číslo
    TOKEN_STRING_LITERAL,   // Textový řetězec

    // Klíčová slova IFJ26
    TOKEN_KW_DEF,           // def
    TOKEN_KW_VAL,           // val
    TOKEN_KW_VAR,           // var
    TOKEN_KW_IF,            // if
    TOKEN_KW_THEN,          // then
    TOKEN_KW_ELSE,          // else
    TOKEN_KW_WHILE,         // while
    TOKEN_KW_DO,            // do
    TOKEN_KW_RETURN,        // return
    TOKEN_KW_IMPORT,        // import

    // Základní operátory 
    TOKEN_PLUS,             // +
    TOKEN_MINUS,            // -
    TOKEN_MUL,              // *
    TOKEN_DIV,              // /
    TOKEN_ASSIGN,           // =
    TOKEN_EQ,               // ==
    TOKEN_NEQ,              // !=
    TOKEN_LT,               // <
    TOKEN_LTE,              // <=
    TOKEN_GT,               // >
    TOKEN_GTE,              // >=
    TOKEN_LPAREN,           // (
    TOKEN_RPAREN,           // )
    TOKEN_COLON,            // :
    TOKEN_COMMA,            // ,
    TOKEN_SEMICOLON,        // ;
    TOKEN_DOT,              // .

    // Odsazení a bloky
    TOKEN_NEWLINE,          // Konec řádku
    TOKEN_INDENT,           // Otevření bloku
    TOKEN_DEDENT,           // Uzavření bloku

    TOKEN_ERROR             // Lexikální chyba (kód 1)
} TokenType;

typedef union {
    long int_val;
    double double_val;
    char *str_val;
} TokenAttribute;

typedef struct {
    TokenType type;
    TokenAttribute attr;
    int line;
} Token;

// Hlavní rozhraní pro načítání dalekého tokenu
Token get_next_token(void);

#endif // SCANNER_H