/**
 * @file scanner.h
 * @brief Lexikalni analyzator pro IFJ26
 *
 * Projekt: Implementace prekladace imperativniho jazyka IFJ26
 * Autor: xnaumem00 (Mariia Naumenko)
 */

#ifndef SCANNER_H
#define SCANNER_H

#include <stdbool.h>

// Typy tokenu
typedef enum {
    TOKEN_EOF,
    TOKEN_IDENTIFIER,
    TOKEN_INT_LITERAL,
    TOKEN_DOUBLE_LITERAL,
    TOKEN_STRING_LITERAL,

    // Klicova slova
    TOKEN_KW_DEF,
    TOKEN_KW_VAL,
    TOKEN_KW_VAR,
    TOKEN_KW_IF,
    TOKEN_KW_THEN,
    TOKEN_KW_ELSE,
    TOKEN_KW_WHILE,
    TOKEN_KW_DO,
    TOKEN_KW_RETURN,
    TOKEN_KW_IMPORT,

    // Datove typy (pisi se s velkym pismenem)
    TOKEN_KW_INT,
    TOKEN_KW_DOUBLE,
    TOKEN_KW_STRING,
    TOKEN_KW_UNIT,
    TOKEN_KW_BOOLEAN,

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

    // Zavorky a dalsi znaky
    TOKEN_LPAREN,
    TOKEN_RPAREN,
    TOKEN_COLON,
    TOKEN_COMMA,
    TOKEN_SEMICOLON,
    TOKEN_DOT,
    TOKEN_AT,

    // Radky a odsazeni
    TOKEN_NEWLINE,
    TOKEN_INDENT,
    TOKEN_DEDENT,

    TOKEN_ERROR
} TokenType;

// Hodnota tokenu podle jeho typu
typedef union {
    long int_val;
    double double_val;
    char *str_val;
} TokenAttribute;

// Jeden token
typedef struct {
    TokenType type;
    TokenAttribute attr;
    int line;
} Token;

// Vrati dalsi token ze vstupu
Token get_next_token(void);

#endif