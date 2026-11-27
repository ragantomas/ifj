/**
* @file codegen.h
* @brief Generace codu pro jazyk ifj26
*
*  Projekt: Implementace překladače imperativního jazyka IFJ26
* Autor:
* xlazarm00 (Maxim Lazarev)

 */

#include "codegen.h"
#include "ast.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CODEGEN_BUFFER_SIZE 2048
#define CODEGEN_TEMP_SIZE 256

// Rekurzivně zpracuje výraz AST a vrátí operand IFJcode26 v bufferu.
static bool codegen_expression(Codegen *gen, AstNode *node, char *result, size_t result_size);

// Převádí literál AST na operand IFJcode26 (int, float, bool nebo string).
static bool codegen_literal(Codegen *gen, AstNode *node, char *result, size_t result_size);

// Vygeneruje unární minus pomocí SUB a dočasné proměnné.
static bool codegen_unary(Codegen *gen, AstNode *node, char *result, size_t result_size);

// Vygeneruje binární operaci; pro operátory vyžadující negaci přidá NOT.
static bool codegen_binary(Codegen *gen, AstNode *node, char *result, size_t result_size);

// Projde příkazy bloku AST v jejich pořadí.
static bool codegen_block(Codegen *gen, AstNode *node);

// Rozhodne podle typu uzlu AST, jaký generátor příkazu zavolat.
static bool codegen_statement(Codegen *gen, AstNode *node);

// Vygeneruje podmínku IF, větev then a případnou větev else.
static bool codegen_if(Codegen *gen, AstNode *node);

// Vygeneruje cyklus WHILE pomocí návěští a podmíněného skoku.
static bool codegen_while(Codegen *gen, AstNode *node);

// Zkopíruje obsah jednoho souborového proudu do druhého.
static bool copy_stream(FILE *src, FILE *dest);

// Projde definice funkcí a vytvoří vstupní bod programu, který zavolá main.
static bool codegen_program(Codegen *gen, AstNode *node);

// Vygeneruje definici funkce v cílovém kódu IFJcode26.
static bool codegen_func_def(Codegen *gen, AstNode *node);

// Vygeneruje předání a inicializaci parametrů funkce.
static bool codegen_param(Codegen *gen, AstNode *node, int index);

// Vygeneruje instrukce pro návrat z funkce a případnou návratovou hodnotu.
static bool codegen_return(Codegen *gen, AstNode *node);

// Vygeneruje volání funkce a uloží její návratovou hodnotu do bufferu.
static bool codegen_func_call(Codegen *gen, AstNode *node, char *result, size_t result_size);

// Uvolní všechny prostředky uložené ve struktuře CodegenDecls.
static void decls_free(CodegenDecls *decls);

// Zaregistruje deklaraci podle jejího názvu.
static bool decls_register(CodegenDecls *decls, const char *name, bool *is_new);

// Vrátí prefix proměnné odpovídající aktuálnímu kontextu generování kódu.
static const char *frame_prefix(const Codegen *gen);

// Vygeneruje kód pro vestavěnou funkci readLine a uloží výsledek do bufferu.
static bool codegen_builtin_read_line(Codegen *gen, AstNode *node, char *result, size_t size);

// Vygeneruje kód pro vestavěnou funkci readInt a uloží výsledek do bufferu.
static bool codegen_builtin_read_int(Codegen *gen, AstNode *node, char *result, size_t size);

// Vygeneruje kód pro vestavěnou funkci readDouble a uloží výsledek do bufferu.
static bool codegen_builtin_read_double(Codegen *gen, AstNode *node, char *result, size_t size);

// Vygeneruje kód pro vestavěnou funkci print.
static bool codegen_builtin_print(Codegen *gen, AstNode *node, char *result, size_t size);

// Vygeneruje kód pro vestavěnou funkci toString a uloží výsledek do bufferu.
static bool codegen_builtin_to_str(Codegen *gen, AstNode *node, char *result, size_t size);

// Vygeneruje kód pro vestavěnou funkci toInt a uloží výsledek do bufferu.
static bool codegen_builtin_to_int(Codegen *gen, AstNode *node, char *result, size_t size);

// Vygeneruje kód pro vestavěnou funkci strLength a uloží výsledek do bufferu.
static bool codegen_builtin_str_length(Codegen *gen, AstNode *node, char *result, size_t size);

// Vygeneruje kód pro vestavěnou funkci substring a uloží výsledek do bufferu.
static bool codegen_builtin_sub_str(Codegen *gen, AstNode *node, char *result, size_t size);

// Vygeneruje kód pro vestavěnou funkci ord a uloží výsledek do bufferu.
static bool codegen_builtin_ord(Codegen *gen, AstNode *node, char *result, size_t size);

// Vygeneruje kód pro vestavěnou funkci chr a uloží výsledek do bufferu.
static bool codegen_builtin_chr(Codegen *gen, AstNode *node, char *result, size_t size);

// Definuje typ ukazatele na funkci, která slouží jako obsluha generování
typedef bool (*BuiltinFn)(Codegen *, AstNode *, char *, size_t);

// Uchovává informace o vestavěné funkci: její název, počet argumentů
typedef struct {
    const char *name;
    int argc;
    BuiltinFn fn;
} BuiltinInfo;

// Uchovava informace o binarni operaci:typ operace, odpovidajici instrukci a informaci o negaci.
typedef struct {
    AstOpType op;
    const char *instruction;
    bool negate;
} BinOpInfo;

// Inicializuje generátor a nastaví výstupní proud.
void codegen_init(Codegen *gen, FILE *out) {
    if (gen == NULL)
        return;
    gen->out = out;
    gen->defs = NULL;
    gen->code = NULL;
    gen->label_counter = 0;
    gen->temp_counter = 0;
    gen->in_function = false;
    gen->declarations.names = NULL;
    gen->declarations.count = 0;
    gen->declarations.capacity = 0;
}
// Ověří, zda se formátování vejde do zadané velikosti bufferu.
static bool format_ok(size_t size, int n) { return n >= 0 && (size_t)n < size; }

// Vygeneruje hlavičku cílového kódu IFJcode26.
void codegen_header(Codegen *gen) { fprintf(gen->out, ".IFJcode26\n"); }

// Vytvoří nové jedinečné návěští a vrátí jeho číslo.
int codegen_new_label(Codegen *gen) { return gen->label_counter++; }

// Vygeneruje instrukci LABEL pro zadané návěští.ы
void codegen_emit_label(Codegen *gen, int label) { fprintf(gen->out, "LABEL $label%d\n", label); }

// Vytvoří novou dočasnou proměnnou a uloží její název do bufferu.
int codegen_new_temp(Codegen *gen, char *buffer, size_t size) {
    if (gen == NULL || gen->defs == NULL || buffer == NULL || size == 0)
        return 0;

    int n = snprintf(buffer, size, "%s$tmp%d", frame_prefix(gen), gen->temp_counter);

    if (!format_ok(size, n))
        return 0;

    if (fprintf(gen->defs, "DEFVAR %s\n", buffer) < 0)
        return 0;

    gen->temp_counter++;
    return 1;
}
// Vypíše jeden řádek generovaného kódu.
void codegen_emit_line(Codegen *gen, const char *line) { fprintf(gen->out, "%s\n", line); }

// Spustí generování cílového kódu.
bool codegen_generate(Codegen *gen, AstNode *root) {
    if (gen == NULL || gen->out == NULL || root == NULL)
        return false;

    FILE *final_out = gen->out;

    gen->defs = tmpfile();
    gen->code = tmpfile();

    if (gen->defs == NULL || gen->code == NULL) {
        if (gen->defs != NULL)
            fclose(gen->defs);
        if (gen->code != NULL)
            fclose(gen->code);

        gen->defs = NULL;
        gen->code = NULL;
        return false;
    }

    gen->out = gen->code;
    gen->in_function = false;

    bool ok = codegen_program(gen, root);

    gen->out = final_out;

    if (ok) {
        codegen_header(gen);
        ok = copy_stream(gen->defs, final_out) && copy_stream(gen->code, final_out);
    }

    fclose(gen->defs);
    fclose(gen->code);
    gen->defs = NULL;
    gen->code = NULL;

    decls_free(&gen->declarations);
    return ok;
}

// Vrati prefix promenne podle aktualniho ramce, ve kterem se generuje kod.
static const char *frame_prefix(const Codegen *gen) { return gen->in_function ? "LF@" : "GF@"; }

// Bezpečně zkopíruje operand/výsledek do výstupního bufferu.
static bool write_result(char *result, size_t result_size, const char *value) {
    int n = snprintf(result, result_size, "%s", value);
    return n >= 0 && (size_t)n < result_size;
}

// Tabulka vestavenych funkci, ktera obsahuje jejich nazvy
static const BuiltinInfo BUILTINS[] = {
    {"print", 1, codegen_builtin_print},
    {"readLine", 0, codegen_builtin_read_line},
    {"readInt", 0, codegen_builtin_read_int},
    {"readDouble", 0, codegen_builtin_read_double},
    {"toStr", 1, codegen_builtin_to_str},
    {"toInt", 1, codegen_builtin_to_int},
    {"strLength", 1, codegen_builtin_str_length},
    {"substr", 3, codegen_builtin_sub_str},
    {"ord", 2, codegen_builtin_ord},
    {"chr", 1, codegen_builtin_chr},
};

// Vyhleda vestavenou funkci podle jejiho nazvu v tabulce BUILTINS.
static const BuiltinInfo *find_builtin(const char *name) {
    if (name == NULL)
        return NULL;

    for (size_t i = 0; i < sizeof(BUILTINS) / sizeof(BUILTINS[0]); i++) {
        if (strcmp(BUILTINS[i].name, name) == 0)
            return &BUILTINS[i];
    }
    return NULL;
}
// Vyhleda vestavenou funkci podle jejiho nazvu v tabulce BUILTINS.
static bool codegen_builtin_arg(Codegen *gen, AstNode *node, int index, char *result,
                                size_t result_size) {
    if (gen == NULL || node == NULL || index < 0 || index >= node->data.FuncCall.arg_count)
        return false;

    return codegen_expression(gen, node->data.FuncCall.args[index], result, result_size);
}
// Zpracuje volani vestavene funkce a deleguje generovani kodu
static bool codegen_builtin_call(Codegen *gen, AstNode *node, char *result, size_t result_size) {
    if (gen == NULL || gen->out == NULL || node == NULL || node->type != NODE_FUNC_CALL ||
        result == NULL || result_size == 0)
        return false;

    const BuiltinInfo *builtin = find_builtin(node->data.FuncCall.func_name);

    if (builtin == NULL || node->data.FuncCall.arg_count != builtin->argc)
        return false;

    return builtin->fn(gen, node, result, result_size);
}
// Vygeneruje instrukci READ pro zadany typ a nastavi nahradni hodnotu, pokud se vstup nepodarilo
// nacist.
static bool codegen_read(Codegen *gen, const char *type, const char *fallback, char *result,
                         size_t result_size) {
    char temp[CODEGEN_TEMP_SIZE];

    if (gen == NULL || gen->out == NULL || !codegen_new_temp(gen, temp, sizeof(temp)))
        return false;

    int ok_label = codegen_new_label(gen);

    if (fprintf(gen->out, "READ %s %s\n", temp, type) < 0 ||
        fprintf(gen->out, "JUMPIFNEQ $label%d %s nil@nil\n", ok_label, temp) < 0 ||
        fprintf(gen->out, "MOVE %s %s\n", temp, fallback) < 0)
        return false;

    codegen_emit_label(gen, ok_label);
    return write_result(result, result_size, temp);
}

static bool codegen_builtin_read_line(Codegen *gen, AstNode *node, char *result, size_t size) {
    (void)node;
    return codegen_read(gen, "string", "string@", result, size);
}

static bool codegen_builtin_read_int(Codegen *gen, AstNode *node, char *result, size_t size) {
    (void)node;
    return codegen_read(gen, "int", "int@0", result, size);
}

static bool codegen_builtin_read_double(Codegen *gen, AstNode *node, char *result, size_t size) {
    (void)node;
    return codegen_read(gen, "float", "float@0x0p+0", result, size);
}

static bool codegen_builtin_str_length(Codegen *gen, AstNode *node, char *result,
                                       size_t result_size) {
    char arg[CODEGEN_BUFFER_SIZE];
    char temp[CODEGEN_TEMP_SIZE];

    if (!codegen_builtin_arg(gen, node, 0, arg, sizeof(arg)) ||
        !codegen_new_temp(gen, temp, sizeof(temp)))
        return false;

    if (fprintf(gen->out, "STRLEN %s %s\n", temp, arg) < 0)
        return false;

    return write_result(result, result_size, temp);
}

static bool codegen_builtin_chr(Codegen *gen, AstNode *node, char *result, size_t result_size) {
    char arg[CODEGEN_BUFFER_SIZE];
    char temp[CODEGEN_TEMP_SIZE];

    if (!codegen_builtin_arg(gen, node, 0, arg, sizeof(arg)) ||
        !codegen_new_temp(gen, temp, sizeof(temp)))
        return false;

    if (fprintf(gen->out, "INT2CHAR %s %s\n", temp, arg) < 0)
        return false;

    return write_result(result, result_size, temp);
}

static bool codegen_builtin_to_int(Codegen *gen, AstNode *node, char *result, size_t result_size) {
    char arg[CODEGEN_BUFFER_SIZE];
    char type[CODEGEN_TEMP_SIZE];
    char temp[CODEGEN_TEMP_SIZE];

    if (!codegen_builtin_arg(gen, node, 0, arg, sizeof(arg)) ||
        !codegen_new_temp(gen, type, sizeof(type)) || !codegen_new_temp(gen, temp, sizeof(temp)))
        return false;

    int int_label = codegen_new_label(gen);
    int end_label = codegen_new_label(gen);

    if (fprintf(gen->out, "TYPE %s %s\n", type, arg) < 0 ||
        fprintf(gen->out, "JUMPIFEQ $label%d %s string@int\n", int_label, type) < 0 ||
        fprintf(gen->out, "FLOAT2INT %s %s\n", temp, arg) < 0 ||
        fprintf(gen->out, "JUMP $label%d\n", end_label) < 0)
        return false;

    codegen_emit_label(gen, int_label);

    if (fprintf(gen->out, "MOVE %s %s\n", temp, arg) < 0)
        return false;

    codegen_emit_label(gen, end_label);
    return write_result(result, result_size, temp);
}

static bool codegen_builtin_ord(Codegen *gen, AstNode *node, char *result, size_t result_size) {
    char str[CODEGEN_BUFFER_SIZE];
    char index[CODEGEN_TEMP_SIZE];
    char length[CODEGEN_TEMP_SIZE];
    char temp[CODEGEN_TEMP_SIZE];

    if (!codegen_builtin_arg(gen, node, 0, str, sizeof(str)) ||
        !codegen_builtin_arg(gen, node, 1, index, sizeof(index)) ||
        !codegen_new_temp(gen, length, sizeof(length)) ||
        !codegen_new_temp(gen, temp, sizeof(temp)))
        return false;

    int invalid_label = codegen_new_label(gen);
    int end_label = codegen_new_label(gen);

    if (fprintf(gen->out, "STRLEN %s %s\n", length, str) < 0 ||
        fprintf(gen->out, "LT %s %s int@0\n", temp, index) < 0 ||
        fprintf(gen->out, "JUMPIFEQ $label%d %s bool@true\n", invalid_label, temp) < 0 ||
        fprintf(gen->out, "LT %s %s %s\n", temp, index, length) < 0 ||
        fprintf(gen->out, "JUMPIFEQ $label%d %s bool@false\n", invalid_label, temp) < 0 ||
        fprintf(gen->out, "STRI2INT %s %s %s\n", temp, str, index) < 0 ||
        fprintf(gen->out, "JUMP $label%d\n", end_label) < 0)
        return false;

    codegen_emit_label(gen, invalid_label);

    if (fprintf(gen->out, "MOVE %s int@-1\n", temp) < 0)
        return false;

    codegen_emit_label(gen, end_label);
    return write_result(result, result_size, temp);
}
// Vygeneruje kod pro vestavenou funkci subStr, ktera vytvori podretezec mezi indexy start a end.
static bool codegen_builtin_sub_str(Codegen *gen, AstNode *node, char *result, size_t result_size) {
    char str[CODEGEN_BUFFER_SIZE];
    char start[CODEGEN_TEMP_SIZE];
    char end[CODEGEN_TEMP_SIZE];
    char length[CODEGEN_TEMP_SIZE];
    char index[CODEGEN_TEMP_SIZE];
    char check[CODEGEN_TEMP_SIZE];
    char character[CODEGEN_TEMP_SIZE];
    char temp[CODEGEN_TEMP_SIZE];

    if (!codegen_builtin_arg(gen, node, 0, str, sizeof(str)) ||
        !codegen_builtin_arg(gen, node, 1, start, sizeof(start)) ||
        !codegen_builtin_arg(gen, node, 2, end, sizeof(end)) ||
        !codegen_new_temp(gen, length, sizeof(length)) ||
        !codegen_new_temp(gen, index, sizeof(index)) ||
        !codegen_new_temp(gen, check, sizeof(check)) ||
        !codegen_new_temp(gen, character, sizeof(character)) ||
        !codegen_new_temp(gen, temp, sizeof(temp)))
        return false;

    int error_label = codegen_new_label(gen);
    int loop_label = codegen_new_label(gen);
    int exit_label = codegen_new_label(gen);

    if (fprintf(gen->out, "STRLEN %s %s\n", length, str) < 0 ||
        fprintf(gen->out, "LT %s %s int@0\n", check, start) < 0 ||
        fprintf(gen->out, "JUMPIFEQ $label%d %s bool@true\n", error_label, check) < 0 ||
        fprintf(gen->out, "LT %s %s int@0\n", check, end) < 0 ||
        fprintf(gen->out, "JUMPIFEQ $label%d %s bool@true\n", error_label, check) < 0 ||
        fprintf(gen->out, "GT %s %s %s\n", check, start, end) < 0 ||
        fprintf(gen->out, "JUMPIFEQ $label%d %s bool@true\n", error_label, check) < 0 ||
        fprintf(gen->out, "LT %s %s %s\n", check, start, length) < 0 ||
        fprintf(gen->out, "JUMPIFEQ $label%d %s bool@false\n", error_label, check) < 0 ||
        fprintf(gen->out, "GT %s %s %s\n", check, end, length) < 0 ||
        fprintf(gen->out, "JUMPIFEQ $label%d %s bool@true\n", error_label, check) < 0 ||
        fprintf(gen->out, "MOVE %s string@\n", temp) < 0 ||
        fprintf(gen->out, "MOVE %s %s\n", index, start) < 0)
        return false;

    codegen_emit_label(gen, loop_label);

    if (fprintf(gen->out, "JUMPIFEQ $label%d %s %s\n", exit_label, index, end) < 0 ||
        fprintf(gen->out, "GETCHAR %s %s %s\n", character, str, index) < 0 ||
        fprintf(gen->out, "CONCAT %s %s %s\n", temp, temp, character) < 0 ||
        fprintf(gen->out, "ADD %s %s int@1\n", index, index) < 0 ||
        fprintf(gen->out, "JUMP $label%d\n", loop_label) < 0)
        return false;

    codegen_emit_label(gen, error_label);

    if (fprintf(gen->out, "EXIT int@40\n") < 0)
        return false;

    codegen_emit_label(gen, exit_label);
    return write_result(result, result_size, temp);
}

static bool codegen_builtin_to_str(Codegen *gen, AstNode *node, char *result, size_t result_size) {
    char arg[CODEGEN_BUFFER_SIZE];
    char type[CODEGEN_TEMP_SIZE];
    char temp[CODEGEN_TEMP_SIZE];

    if (!codegen_builtin_arg(gen, node, 0, arg, sizeof(arg)) ||
        !codegen_new_temp(gen, type, sizeof(type)) || !codegen_new_temp(gen, temp, sizeof(temp)))
        return false;

    int int_label = codegen_new_label(gen);
    int float_label = codegen_new_label(gen);
    int string_label = codegen_new_label(gen);
    int bool_label = codegen_new_label(gen);
    int end_label = codegen_new_label(gen);

    if (fprintf(gen->out, "TYPE %s %s\n", type, arg) < 0 ||
        fprintf(gen->out, "JUMPIFEQ $label%d %s string@int\n", int_label, type) < 0 ||
        fprintf(gen->out, "JUMPIFEQ $label%d %s string@float\n", float_label, type) < 0 ||
        fprintf(gen->out, "JUMPIFEQ $label%d %s string@string\n", string_label, type) < 0 ||
        fprintf(gen->out, "JUMPIFEQ $label%d %s string@bool\n", bool_label, type) < 0 ||
        fprintf(gen->out, "MOVE %s string@()\n", temp) < 0 ||
        fprintf(gen->out, "JUMP $label%d\n", end_label) < 0)
        return false;

    codegen_emit_label(gen, int_label);

    if (fprintf(gen->out, "INT2STR %s %s\n", temp, arg) < 0 ||
        fprintf(gen->out, "JUMP $label%d\n", end_label) < 0)
        return false;

    codegen_emit_label(gen, float_label);

    if (fprintf(gen->out, "FLOAT2STR %s %s\n", temp, arg) < 0 ||
        fprintf(gen->out, "JUMP $label%d\n", end_label) < 0)
        return false;

    codegen_emit_label(gen, string_label);

    if (fprintf(gen->out, "MOVE %s %s\n", temp, arg) < 0 ||
        fprintf(gen->out, "JUMP $label%d\n", end_label) < 0)
        return false;

    codegen_emit_label(gen, bool_label);

    if (fprintf(gen->out, "MOVE %s string@false\n", temp) < 0 ||
        fprintf(gen->out, "JUMPIFNEQ $label%d %s bool@true\n", end_label, arg) < 0 ||
        fprintf(gen->out, "MOVE %s string@true\n", temp) < 0)
        return false;

    codegen_emit_label(gen, end_label);
    return write_result(result, result_size, temp);
}

static bool codegen_builtin_print(Codegen *gen, AstNode *node, char *result, size_t result_size) {
    char arg[CODEGEN_BUFFER_SIZE];
    char type[CODEGEN_TEMP_SIZE];

    if (!codegen_builtin_arg(gen, node, 0, arg, sizeof(arg)) ||
        !codegen_new_temp(gen, type, sizeof(type)))
        return false;

    int unit_label = codegen_new_label(gen);
    int end_label = codegen_new_label(gen);

    if (fprintf(gen->out, "TYPE %s %s\n", type, arg) < 0 ||
        fprintf(gen->out, "JUMPIFEQ $label%d %s string@nil\n", unit_label, type) < 0 ||
        fprintf(gen->out, "WRITE %s\n", arg) < 0 ||
        fprintf(gen->out, "JUMP $label%d\n", end_label) < 0)
        return false;

    codegen_emit_label(gen, unit_label);

    if (fprintf(gen->out, "WRITE string@()\n") < 0)
        return false;

    codegen_emit_label(gen, end_label);
    return write_result(result, result_size, "nil@nil");
}

// Vygeneruje deklaraci globální proměnné.
bool codegen_declare_variable(Codegen *gen, const char *name) {
    if (gen == NULL || gen->defs == NULL || name == NULL)
        return false;

    bool is_new = false;

    if (!decls_register(&gen->declarations, name, &is_new))
        return false;

    if (!is_new)
        return true;

    return fprintf(gen->defs, "DEFVAR %s%s\n", frame_prefix(gen), name) >= 0;
}
// Vygeneruje binární operaci se dvěma operandy a cílovou proměnnou.
void codegen_binary_op(Codegen *gen, const char *op, const char *dest, const char *left,
                       const char *right) {
    fprintf(gen->out, "%s %s %s %s\n", op, dest, left, right);
}
// Určí, které znaky řetězce je třeba escapovat ve výstupním formátu.
static bool needs_escape(unsigned char c) { return c <= 32 || c == '#' || c == '\\'; }
// Převede speciální znaky řetězce na číselné escape sekvence.
bool codegen_escape_string(const char *input, char *output, size_t output_size) {
    if (input == NULL || output == NULL || output_size == 0) {
        return false;
    }

    size_t j = 0;

    for (const unsigned char *p = (const unsigned char *)input; *p != '\0'; ++p) {
        size_t need = needs_escape(*p) ? 4 : 1;

        if (need >= output_size - j) {
            output[0] = '\0';
            return false;
        }

        if (need == 4) {
            output[j++] = '\\';
            output[j++] = (char)('0' + *p / 100);
            output[j++] = (char)('0' + *p / 10 % 10);
            output[j++] = (char)('0' + *p % 10);
        } else {
            output[j++] = (char)*p;
        }
    }

    output[j] = '\0';
    return true;
}

// Tabulka mapuje operátory AST na instrukce IFJcode26 a případné negování.
static const BinOpInfo BIN_OPS[] = {
    {OP_ADD, "ADD", false}, {OP_SUB, "SUB", false}, {OP_MUL, "MUL", false}, {OP_DIV, "DIV", false},
    {OP_EQ, "EQ", false},   {OP_NEQ, "EQ", true},   {OP_LT, "LT", false},   {OP_LTE, "GT", true},
    {OP_GT, "GT", false},   {OP_GTE, "LT", true},
};

// Vyhledá popis instrukce pro daný operátor AST.
static const BinOpInfo *find_bin_op(AstOpType op) {
    for (size_t i = 0; i < sizeof(BIN_OPS) / sizeof(BIN_OPS[0]); i++) {
        if (BIN_OPS[i].op == op)
            return &BIN_OPS[i];
    }
    return NULL;
}

// Vygeneruje unární minus pomocí SUB a dočasné proměnné.
static bool codegen_unary(Codegen *gen, AstNode *node, char *result, size_t result_size) {
    if (node->data.UnaryOp.op != OP_UNARY_MINUS)
        return false;

    char operand[CODEGEN_BUFFER_SIZE];
    char temp[CODEGEN_TEMP_SIZE];

    if (!codegen_expression(gen, node->data.UnaryOp.operand, operand, sizeof(operand)))
        return false;

    if (!codegen_new_temp(gen, temp, sizeof(temp)))
        return false;

    fprintf(gen->out, "SUB %s int@0 %s\n", temp, operand);

    return write_result(result, result_size, temp);
}
// Vygeneruje binární operaci; pro operátory vyžadující negaci přidá NOT.
static bool codegen_binary(Codegen *gen, AstNode *node, char *result, size_t result_size) {
    const BinOpInfo *info = find_bin_op(node->data.BinOp.op);
    if (info == NULL)
        return false;

    char left[CODEGEN_BUFFER_SIZE];
    char right[CODEGEN_BUFFER_SIZE];
    char temp[CODEGEN_TEMP_SIZE];

    if (!codegen_expression(gen, node->data.BinOp.left, left, sizeof(left)) ||
        !codegen_expression(gen, node->data.BinOp.right, right, sizeof(right)))
        return false;

    if (!codegen_new_temp(gen, temp, sizeof(temp)))
        return false;

    fprintf(gen->out, "%s %s %s %s\n", info->instruction, temp, left, right);

    if (info->negate)
        fprintf(gen->out, "NOT %s %s\n", temp, temp);

    return write_result(result, result_size, temp);
}
// Rekurzivně zpracuje výraz AST a vrátí operand IFJcode26 v bufferu.
static bool codegen_expression(Codegen *gen, AstNode *node, char *result, size_t result_size) {
    if (gen == NULL || node == NULL || result == NULL || result_size == 0)
        return false;

    switch (node->type) {
    case NODE_LITERAL:
        return codegen_literal(gen, node, result, result_size);

    case NODE_VAR_REF:
        if (node->data.VarRef.name == NULL)
            return false;
        return format_ok(result_size, snprintf(result, result_size, "%s%s", frame_prefix(gen),
                                               node->data.VarRef.name));

    case NODE_UNARY_OP:
        return codegen_unary(gen, node, result, result_size);

    case NODE_BIN_OP:
        return codegen_binary(gen, node, result, result_size);

    case NODE_FUNC_CALL:
        return codegen_func_call(gen, node, result, result_size);

    default:
        return false;
    }
}
// Kontroluje, zda se formátovaný výsledek vešel do bufferu.
static bool format_result(size_t result_size, int n) { return n >= 0 && (size_t)n < result_size; }
// Převádí literál AST na operand IFJcode26 (int, float, bool nebo string).
static bool codegen_literal(Codegen *gen, AstNode *node, char *result, size_t result_size) {
    (void)gen;

    switch (node->data.Literal.type) {
    case AST_TYPE_INT:
        return format_result(result_size, snprintf(result, result_size, "int@%lld",
                                                   (long long)node->data.Literal.int_val));

    case AST_TYPE_DOUBLE:
        return format_result(
            result_size, snprintf(result, result_size, "float@%a", node->data.Literal.double_val));

    case AST_TYPE_BOOL:
        return format_result(result_size, snprintf(result, result_size, "bool@%s",
                                                   node->data.Literal.int_val ? "true" : "false"));

    case AST_TYPE_STRING: {
        char escaped[CODEGEN_BUFFER_SIZE];

        if (node->data.Literal.string_val == NULL ||
            !codegen_escape_string(node->data.Literal.string_val, escaped, sizeof(escaped)))
            return false;

        return format_result(result_size, snprintf(result, result_size, "string@%s", escaped));
    }

    default:
        return false;
    }
}
// Vygeneruje deklaraci proměnné a případně její počáteční hodnotu.
static bool codegen_var_decl(Codegen *gen, AstNode *node) {
    if (gen == NULL || node == NULL)
        return false;

    const char *name = node->data.VarDecl.name;
    AstNode *expr = node->data.VarDecl.expr;

    if (name == NULL)
        return false;

    if (!codegen_declare_variable(gen, name))
        return false;

    if (expr == NULL)
        return true;

    char value[CODEGEN_BUFFER_SIZE];

    if (!codegen_expression(gen, expr, value, sizeof(value)))
        return false;

    return fprintf(gen->out, "MOVE %s%s %s\n", frame_prefix(gen), name, value) >= 0;
}
// Vygeneruje přiřazení hodnoty do již deklarované proměnné.
static bool codegen_assign(Codegen *gen, AstNode *node) {
    if (gen == NULL || node == NULL)
        return false;

    const char *name = node->data.Assign.name;
    AstNode *value_node = node->data.Assign.value;

    if (name == NULL || value_node == NULL)
        return false;

    char value[CODEGEN_BUFFER_SIZE];

    if (!codegen_expression(gen, value_node, value, sizeof(value)))
        return false;

    return fprintf(gen->out, "MOVE %s%s %s\n", frame_prefix(gen), name, value) >= 0;
}
// Projde příkazy bloku AST v jejich pořadí.
static bool codegen_block(Codegen *gen, AstNode *node) {
    if (gen == NULL || node == NULL || node->type != NODE_BLOCK)
        return false;

    AstNode **stmts = node->data.Block.stmts;
    int count = node->data.Block.stmts_count;

    for (int i = 0; i < count; i++) {
        if (!codegen_statement(gen, stmts[i]))
            return false;
    }

    return true;
}
// Rozhodne podle typu uzlu AST, jaký generátor příkazu zavolat.
static bool codegen_statement(Codegen *gen, AstNode *node) {
    if (gen == NULL || node == NULL)
        return false;

    switch (node->type) {
    case NODE_BLOCK:
        return codegen_block(gen, node);

    case NODE_VAR_DECL:
        return codegen_var_decl(gen, node);

    case NODE_ASSIGN:
        return codegen_assign(gen, node);

    case NODE_IF:
        return codegen_if(gen, node);

    case NODE_WHILE:
        return codegen_while(gen, node);

    case NODE_RETURN:
        return codegen_return(gen, node);
    case NODE_FUNC_CALL: {
        char discard[CODEGEN_BUFFER_SIZE];
        return codegen_func_call(gen, node, discard, sizeof(discard));
    }

    default:
        return false;
    }
}
// Vygeneruje podmínku IF, větev then a případnou větev else.
static bool codegen_if(Codegen *gen, AstNode *node) {
    if (gen == NULL || gen->out == NULL || node == NULL)
        return false;

    AstNode *cond = node->data.IfStmt.cond;
    AstNode *then_block = node->data.IfStmt.then_block;
    AstNode *else_block = node->data.IfStmt.else_block;

    if (cond == NULL || then_block == NULL)
        return false;

    char condition[CODEGEN_BUFFER_SIZE];

    if (!codegen_expression(gen, cond, condition, sizeof(condition)))
        return false;

    int else_label = codegen_new_label(gen);

    if (fprintf(gen->out, "JUMPIFEQ $label%d %s bool@false\n", else_label, condition) < 0)
        return false;

    if (!codegen_block(gen, then_block))
        return false;

    if (else_block == NULL) {
        codegen_emit_label(gen, else_label);
        return true;
    }

    int end_label = codegen_new_label(gen);

    if (fprintf(gen->out, "JUMP $label%d\n", end_label) < 0)
        return false;

    codegen_emit_label(gen, else_label);

    if (!codegen_block(gen, else_block))
        return false;

    codegen_emit_label(gen, end_label);

    return true;
}
// Vygeneruje cyklus WHILE pomocí návěští a podmíněného skoku.
static bool codegen_while(Codegen *gen, AstNode *node) {
    if (gen == NULL || gen->out == NULL || node == NULL)
        return false;

    AstNode *cond = node->data.WhileStmt.cond;
    AstNode *body = node->data.WhileStmt.body;

    if (cond == NULL || body == NULL)
        return false;

    char condition[CODEGEN_BUFFER_SIZE];
    int start_label = codegen_new_label(gen);
    int end_label = codegen_new_label(gen);

    codegen_emit_label(gen, start_label);

    if (!codegen_expression(gen, cond, condition, sizeof(condition)))
        return false;

    if (fprintf(gen->out, "JUMPIFEQ $label%d %s bool@false\n", end_label, condition) < 0)
        return false;

    if (!codegen_block(gen, body))
        return false;

    if (fprintf(gen->out, "JUMP $label%d\n", start_label) < 0)
        return false;

    codegen_emit_label(gen, end_label);

    return true;
}
// Zkopíruje obsah jednoho souborového proudu do druhého.
static bool copy_stream(FILE *src, FILE *dest) {
    if (src == NULL || dest == NULL)
        return false;

    rewind(src);

    char buffer[CODEGEN_BUFFER_SIZE];
    size_t bytes_read;

    while ((bytes_read = fread(buffer, 1, sizeof(buffer), src)) > 0) {
        if (fwrite(buffer, 1, bytes_read, dest) != bytes_read)
            return false;
    }

    return !ferror(src);
}
// Vygeneruje předání argumentu funkce do lokální proměnné rámce LF.
static bool codegen_param(Codegen *gen, AstNode *node, int index) {
    if (gen == NULL || gen->out == NULL || node == NULL || node->type != NODE_PARAM ||
        node->data.Param.name == NULL)
        return false;

    if (!codegen_declare_variable(gen, node->data.Param.name))
        return false;

    return fprintf(gen->out, "MOVE LF@%s LF@%%%d\n", node->data.Param.name, index + 1) >= 0;
}
// Vygeneruje definici funkce, její parametry, tělo a návratové instrukce.
static bool codegen_func_def(Codegen *gen, AstNode *node) {
    if (gen == NULL || gen->out == NULL || node == NULL || node->type != NODE_FUNC_DEF ||
        node->data.FuncDef.name == NULL || node->data.FuncDef.body == NULL)
        return false;

    FILE *saved_out = gen->out;
    FILE *saved_defs = gen->defs;
    FILE *saved_code = gen->code;
    bool saved_in = gen->in_function;
    CodegenDecls saved_decls = gen->declarations;

    gen->declarations.names = NULL;
    gen->declarations.count = 0;
    gen->declarations.capacity = 0;

    FILE *fdefs = tmpfile();
    FILE *fcode = tmpfile();
    bool ok = (fdefs != NULL && fcode != NULL);

    if (ok) {
        gen->defs = fdefs;
        gen->code = fcode;
        gen->out = fcode;
        gen->in_function = true;

        ok = fprintf(fdefs, "DEFVAR LF@%%retval\n") >= 0 &&
             fprintf(fcode, "MOVE LF@%%retval nil@nil\n") >= 0;

        for (int i = 0; ok && i < node->data.FuncDef.param_count; i++)
            ok = codegen_param(gen, node->data.FuncDef.params[i], i);

        if (ok)
            ok = codegen_block(gen, node->data.FuncDef.body);

        if (ok)
            ok = fprintf(fcode, "POPFRAME\nRETURN\n") >= 0;
    }

    decls_free(&gen->declarations);
    gen->declarations = saved_decls;
    gen->out = saved_out;
    gen->defs = saved_defs;
    gen->code = saved_code;
    gen->in_function = saved_in;

    if (ok) {
        ok = fprintf(gen->out, "\nLABEL $func$%s\nPUSHFRAME\n", node->data.FuncDef.name) >= 0 &&
             copy_stream(fdefs, gen->out) && copy_stream(fcode, gen->out);
    }

    if (fdefs != NULL)
        fclose(fdefs);
    if (fcode != NULL)
        fclose(fcode);

    return ok;
}
// Vygeneruje návrat z funkce a případně uloží návratovou hodnotu.
static bool codegen_return(Codegen *gen, AstNode *node) {
    if (gen == NULL || gen->out == NULL || node == NULL || node->type != NODE_RETURN ||
        !gen->in_function)
        return false;

    AstNode *expr = node->data.ReturnStmt.expr;

    if (expr != NULL) {
        char value[CODEGEN_BUFFER_SIZE];

        if (!codegen_expression(gen, expr, value, sizeof(value)))
            return false;

        if (fprintf(gen->out, "MOVE LF@%%retval %s\n", value) < 0)
            return false;
    }

    return fprintf(gen->out, "POPFRAME\nRETURN\n") >= 0;
}
// Vygeneruje volání uživatelské nebo vestavěné funkce.
static bool codegen_func_call(Codegen *gen, AstNode *node, char *result, size_t result_size) {
    if (gen == NULL || gen->out == NULL || node == NULL || node->type != NODE_FUNC_CALL ||
        result == NULL || result_size == 0 || node->data.FuncCall.func_name == NULL)
        return false;

    const BuiltinInfo *builtin = find_builtin(node->data.FuncCall.func_name);

    if (builtin != NULL)
        return codegen_builtin_call(gen, node, result, result_size);
    int argc = node->data.FuncCall.arg_count;
    char (*args)[CODEGEN_BUFFER_SIZE] = NULL;
    bool ok = true;

    if (argc > 0) {
        args = malloc((size_t)argc * sizeof(*args));

        if (args == NULL)
            return false;
    }

    for (int i = 0; ok && i < argc; i++)
        ok = codegen_expression(gen, node->data.FuncCall.args[i], args[i], CODEGEN_BUFFER_SIZE);

    if (ok)
        ok = fprintf(gen->out, "CREATEFRAME\n") >= 0;

    for (int i = 0; ok && i < argc; i++) {
        ok = fprintf(gen->out, "DEFVAR TF@%%%d\n", i + 1) >= 0 &&
             fprintf(gen->out, "MOVE TF@%%%d %s\n", i + 1, args[i]) >= 0;
    }

    free(args);

    if (!ok)
        return false;

    if (fprintf(gen->out, "CALL $func$%s\n", node->data.FuncCall.func_name) < 0)
        return false;

    char temp[CODEGEN_TEMP_SIZE];

    if (!codegen_new_temp(gen, temp, sizeof(temp)))
        return false;

    if (fprintf(gen->out, "MOVE %s TF@%%retval\n", temp) < 0)
        return false;

    return write_result(result, result_size, temp);
}
// Uvolní paměť všech názvů uložených v registru deklarací.
static void decls_free(CodegenDecls *decls) {
    if (decls == NULL)
        return;

    for (size_t i = 0; i < decls->count; i++)
        free(decls->names[i]);

    free(decls->names);
    decls->names = NULL;
    decls->count = 0;
    decls->capacity = 0;
}
// Zaregistruje název deklarace a zjistí, zda již byl zaregistrován.
static bool decls_register(CodegenDecls *decls, const char *name, bool *is_new) {
    for (size_t i = 0; i < decls->count; i++) {
        if (strcmp(decls->names[i], name) == 0) {
            *is_new = false;
            return true;
        }
    }

    if (decls->count == decls->capacity) {
        size_t new_capacity = decls->capacity == 0 ? 8 : decls->capacity * 2;
        char **new_names = realloc(decls->names, new_capacity * sizeof(char *));

        if (new_names == NULL)
            return false;

        decls->names = new_names;
        decls->capacity = new_capacity;
    }

    size_t len = strlen(name) + 1;
    char *copy = malloc(len);

    if (copy == NULL)
        return false;

    memcpy(copy, name, len);
    decls->names[decls->count++] = copy;
    *is_new = true;
    return true;
}
// Projde definice funkcí a vytvoří vstupní bod programu, který zavolá main.
static bool codegen_program(Codegen *gen, AstNode *node) {
    if (gen == NULL || gen->out == NULL || node == NULL || node->type != NODE_PROGRAM)
        return false;

    if (fprintf(gen->out, "JUMP $$main\n") < 0)
        return false;

    for (int i = 0; i < node->data.Program.func_count; i++) {
        AstNode *func = node->data.Program.functions[i];

        if (func == NULL || func->type != NODE_FUNC_DEF)
            return false;

        if (!codegen_func_def(gen, func))
            return false;
    }

    return fprintf(gen->out, "\nLABEL $$main\n"
                             "CREATEFRAME\n"
                             "CALL $func$main\n"
                             "EXIT int@0\n") >= 0;
}
