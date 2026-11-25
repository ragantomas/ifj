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
#include <string.h>

#define CODEGEN_BUFFER_SIZE 1024
#define CODEGEN_TEMP_SIZE 64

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
static bool codegen_param(Codegen *gen, AstNode *node);
// Vygeneruje instrukce pro návrat z funkce a případnou návratovou hodnotu.
static bool codegen_return(Codegen *gen, AstNode *node);
// Vygeneruje volání funkce a uloží její návratovou hodnotu do bufferu.
static bool codegen_func_call(Codegen *gen, AstNode *node, char *result, size_t result_size);
// Inicializuje generátor a nastaví výstupní proud.
// Inicializuje generátor a nastaví výstupní proud.
void codegen_init(Codegen *gen, FILE *out) {
    gen->out = out;
    gen->defs = NULL;
    gen->code = NULL;
    gen->label_counter = 0;
    gen->temp_counter = 0;
}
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

    int result = snprintf(buffer, size, "GF@tmp%d", gen->temp_counter);

    if (result < 0 || (size_t)result >= size)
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

    bool ok;

    if (root->type == NODE_PROGRAM)
        ok = codegen_program(gen, root);
    else
        ok = codegen_statement(gen, root);

    gen->out = final_out;

    if (ok) {
        codegen_header(gen);
        ok = copy_stream(gen->defs, final_out);

        if (ok)
            ok = copy_stream(gen->code, final_out);
    }

    fclose(gen->defs);
    fclose(gen->code);

    gen->defs = NULL;
    gen->code = NULL;

    return ok;
}
// Vygeneruje deklaraci globální proměnné.
bool codegen_declare_variable(Codegen *gen, const char *name) {
    if (gen == NULL || gen->defs == NULL || name == NULL)
        return false;

    return fprintf(gen->defs, "DEFVAR GF@%s\n", name) >= 0;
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
typedef struct {
    AstOpType op;
    const char *instruction;
    bool negate;
} BinOpInfo;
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
// Bezpečně zkopíruje operand/výsledek do výstupního bufferu.
static bool write_result(char *result, size_t result_size, const char *value) {
    int n = snprintf(result, result_size, "%s", value);
    return n >= 0 && (size_t)n < result_size;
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
    if (node == NULL)
        return false;

    switch (node->type) {
    case NODE_LITERAL:
        return codegen_literal(gen, node, result, result_size);

    case NODE_VAR_REF: {
        int n = snprintf(result, result_size, "GF@%s", node->data.VarRef.name);
        return n >= 0 && (size_t)n < result_size;
    }

    case NODE_UNARY_OP:
        return codegen_unary(gen, node, result, result_size);

    case NODE_BIN_OP:
        return codegen_binary(gen, node, result, result_size);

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

    return fprintf(gen->out, "MOVE GF@%s %s\n", name, value) >= 0;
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

    return fprintf(gen->out, "MOVE GF@%s %s\n", name, value) > 0;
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

    char buffer[4096];
    size_t bytes_read;

    while ((bytes_read = fread(buffer, 1, sizeof(buffer), src)) > 0) {
        if (fwrite(buffer, 1, bytes_read, dest) != bytes_read)
            return false;
    }

    return !ferror(src);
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

    return fprintf(gen->out, "LABEL $$main\n"
                             "CREATEFRAME\n"
                             "CALL $func$main\n"
                             "EXIT int@0\n") >= 0;
}

static bool codegen_func_def(Codegen *gen, AstNode *node)
{
    (void)gen;
    (void)node;
    return false;
}

static bool codegen_param(Codegen *gen, AstNode *node)
{
    (void)gen;
    (void)node;
    return false;
}

static bool codegen_return(Codegen *gen, AstNode *node)
{
    (void)gen;
    (void)node;
    return false;
}

static bool codegen_func_call(Codegen *gen, AstNode *node,
                              char *result, size_t result_size)
{
    (void)gen;
    (void)node;
    (void)result;
    (void)result_size;
    return false;
}
