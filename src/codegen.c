/**
* @file codegen.h
* @brief Generace codu pro jazyk ifj26
*
*  Projekt: Implementace překladače imperativního jazyka IFJ26
* Autor:
* xlazrm00 (Maxim Lazarev)

 */

#include "codegen.h"

void codegen_init(Codegen *gen, FILE *out) // Inicializuje generátor a nastaví výstupní proud.
{
    gen->out = out;
    gen->label_counter = 0;
    gen->temp_counter = 0;
}
void codegen_header(Codegen *gen) // Vygeneruje hlavičku cílového kódu IFJcode26.ы
{
    fprintf(gen->out, ".IFJcode26\n");
}
int codegen_new_label(Codegen *gen) // Vytvoří nové jedinečné návěští a vrátí jeho číslo.
{
    return gen->label_counter++;
}
void codegen_emit_label(Codegen *gen, int label) // Vygeneruje instrukci LABEL pro zadané návěští.ы
{
    fprintf(gen->out, "LABEL label%d\n", label);
}

void codegen_expression()
{
}
int codegen_new_temp(Codegen *gen, char *buffer, size_t size) // Vytvoří novou dočasnou proměnnou a uloží její název do bufferu.
{
    int result = snprintf(
        buffer,
        size,
        "GF@tmp%d",
        gen->temp_counter);

    if (result < 0 || (size_t)result >= size)
    {
        return 0;
    }

    gen->temp_counter++;

    fprintf(gen->out, "DEFVAR %s\n", buffer);

    return 1;
}
void codegen_emit_line(Codegen *gen, const char *line) // Vypíše jeden řádek generovaného kódu.
{
    fprintf(gen->out, "%s\n", line);
}
void codegen_generate(Codegen *gen) // Spustí generování cílového kódu.
{
    codegen_header(gen);

    char temp[64];
    // Testy:
    codegen_new_temp(gen, temp, sizeof(temp));
    fprintf(gen->out, "ADD %s int@5 int@3\n", temp);

    codegen_new_temp(gen, temp, sizeof(temp));
    fprintf(gen->out, "MUL %s GF@tmp0 int@2\n", temp);

    int label = codegen_new_label(gen);
    codegen_emit_label(gen, label);
    codegen_header(gen);
    codegen_declare_variable(gen, "x");
    codegen_assign_int(gen, "x", 10);
    codegen_declare_variable(gen, "name");
    codegen_assign_string(gen, "name", "Max");

    codegen_declare_variable(gen, "active");
    codegen_assign_bool(gen, "active", true);
    codegen_declare_variable(gen, "result");

    codegen_binary_op(gen, "ADD",
                      "GF@result", "int@10", "int@5");

    codegen_binary_op(gen, "SUB",
                      "GF@result", "int@20", "int@5");

    codegen_binary_op(gen, "MUL",
                      "GF@result", "int@4", "int@5");

    codegen_binary_op(gen, "IDIV",
                      "GF@result", "int@20", "int@4");
}
void codegen_declare_variable(Codegen *gen, const char *name) // Vygeneruje deklaraci globální proměnné.
{
    fprintf(gen->out, "DEFVAR GF@%s\n", name);
}

void codegen_assign_int(Codegen *gen, const char *name, int value)
{
    fprintf(gen->out, "MOVE GF@%s int@%d\n", name, value);
}
void codegen_assign_string(Codegen *gen, const char *name, const char *value) // Přiřadí řetězcovou hodnotu globální proměnné.
{
    fprintf(gen->out, "MOVE GF@%s string@%s\n", name, value);
}

void codegen_assign_bool(Codegen *gen, const char *name, bool value) // Přiřadí logickou hodnotu globální proměnné.
{
    fprintf(gen->out, "MOVE GF@%s bool@%s\n",
            name, value ? "true" : "false");
}
void codegen_binary_op( // Vygeneruje binární operaci se dvěma operandy a cílovou proměnnou.
    Codegen *gen,
    const char *op,
    const char *dest,
    const char *left,
    const char *right)
{
    fprintf(gen->out, "%s %s %s %s\n",
            op, dest, left, right);
}
