/**
* @file codegen.h
* @brief Rozhrani pro generace codu pro jazyk ifj26
*
*  Projekt: Implementace překladače imperativního jazyka IFJ26
* Autor:
* xlazrm00 (Maxim Lazarev)

 */
#ifndef CODEGEN_H
#define CODEGEN_H

#include <stdio.h>

typedef struct ASTNode ASTNode;

typedef struct
{
    FILE *out;
    int label_counter;
} Codegen;

void codegen_init(Codegen *gen, FILE *out);
void codegen_generate(Codegen *gen, ASTNode *root);
void codegen_header(Codegen *gen);
void codegen_emit_line(Codegen *gen, const char *line);
int codegen_new_label(Codegen *gen);

#endif
