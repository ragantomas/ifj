/**
* @file codegen.h
* @brief Generace codu pro jazyk ifj26
*
*  Projekt: Implementace překladače imperativního jazyka IFJ26
* Autor:
* xlazrm00 (Maxim Lazarev)

 */

#include "codegen.h"

void codegen_init(Codegen *gen, FILE *out)
{
    gen->out = out;
}
void codegen_header(Codegen *gen)
{
    fprintf(gen->out, ".IFJcode26\n");
}
void codegen_new_label(Codegen *gen)
{
}
void codegen_expression()
{
}
void codegen_statement()
{
}
void codegen_generate(Codegen *gen)
{
    codegen_header(gen);
    codegen_emit_line(gen, "# test");
}
