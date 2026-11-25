/**
* @file codegen.h
* @brief Rozhrani pro generace codu pro jazyk ifj26
*
*  Projekt: Implementace překladače imperativního jazyka IFJ26
* Autor:
* xlazarm00 (Maxim Lazarev)

 */
#ifndef CODEGEN_H
#define CODEGEN_H

#include "ast.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>

typedef struct
{
    char **names;
    size_t count;
    size_t capacity;
} CodegenDecls;

typedef struct // Struktura uchovávající stav generátoru IFJcode26.
{
    FILE *out;
    FILE *defs;
    FILE *code;
    int label_counter;
    int temp_counter;
    bool in_function;
    CodegenDecls declarations;
} Codegen;

void codegen_init(Codegen *gen,
                  FILE *out); // Inicializuje generátor a nastaví výstupní proud.

bool codegen_generate(Codegen *gen,
                      AstNode *root); // Spustí generování cílového kódu na základě AST.

void codegen_header(Codegen *gen); // Vygeneruje hlavičku cílového kódu IFJcode26.

void codegen_emit_line(Codegen *gen, const char *line); // Vypíše jeden řádek generovaného kódu.

int codegen_new_label(Codegen *gen);              // Vytvoří nové jedinečné návěští a vrátí jeho číslo.
void codegen_emit_label(Codegen *gen, int label); // Vygeneruje instrukci LABEL pro zadané návěští.

int codegen_new_temp(Codegen *gen, char *buffer,
                     size_t size); // Vytvoří novou dočasnou proměnnou a uloží
                                   // její název do bufferu.
bool codegen_declare_variable(Codegen *gen,
                              const char *name); // Vygeneruje deklaraci globální proměnné.
void codegen_binary_op(Codegen *gen, const char *op, const char *dest, const char *left,
                       const char *right);
bool codegen_escape_string( // Escape řetězců
    const char *input, char *output, size_t output_size);

#endif
