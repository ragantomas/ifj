/**
* @file codegen.h
* @brief Generace codu pro jazyk ifj26
*
*  Projekt: Implementace překladače imperativního jazyka IFJ26
* Autor:
* xlazrm00 (Maxim Lazarev)

 */

#include "codegen.h"
#include "ast.h"

#include <stdio.h>
#include <string.h>
static bool codegen_expression(Codegen *gen, AstNode *node,
                               char *result, size_t result_size);

static bool codegen_literal(Codegen *gen, AstNode *node,
                            char *result, size_t result_size);

static bool codegen_unary(Codegen *gen, AstNode *node,
                          char *result, size_t result_size);

static bool codegen_binary(Codegen *gen, AstNode *node,
                           char *result, size_t result_size);
static bool codegen_block(Codegen *gen, AstNode *node);
static bool codegen_statement(Codegen *gen, AstNode *node);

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
void codegen_generate(Codegen *gen, AstNode *root) // Spustí generování cílového kódu.
{
}

bool codegen_declare_variable(Codegen *gen, const char *name) // Vygeneruje deklaraci globální proměnné.
{
    if (gen == NULL || gen->out == NULL || name == NULL)
        return false;

    return fprintf(gen->out, "DEFVAR GF@%s\n", name) >= 0;
}

void codegen_assign_int(Codegen *gen, const char *name, int value)
{
    fprintf(gen->out, "MOVE GF@%s int@%d\n", name, value);
}
void codegen_assign_string(Codegen *gen, const char *name, const char *value) // Přiřadí řetězcovou hodnotu globální proměnné.
{
    char escaped[1024];

    if (!codegen_escape_string(value, escaped, sizeof(escaped)))
    {
        return;
    }

    fprintf(gen->out, "MOVE GF@%s string@%s\n", name, escaped);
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
static bool needs_escape(unsigned char c)
{
    return c <= 32 || c == '#' || c == '\\';
}

bool codegen_escape_string(
    const char *input,
    char *output,
    size_t output_size)
{
    if (input == NULL || output == NULL || output_size == 0)
    {
        return false;
    }

    size_t j = 0;

    for (const unsigned char *p = (const unsigned char *)input; *p != '\0'; ++p)
    {
        size_t need = needs_escape(*p) ? 4 : 1;

        if (need >= output_size - j)
        {
            output[0] = '\0';
            return false;
        }

        if (need == 4)
        {
            output[j++] = '\\';
            output[j++] = (char)('0' + *p / 100);
            output[j++] = (char)('0' + *p / 10 % 10);
            output[j++] = (char)('0' + *p % 10);
        }
        else
        {
            output[j++] = (char)*p;
        }
    }

    output[j] = '\0';
    return true;
}
typedef struct
{
    AstOpType op;
    const char *instruction;
    bool negate;
} BinOpInfo;

static const BinOpInfo BIN_OPS[] = {
    {OP_ADD, "ADD", false},
    {OP_SUB, "SUB", false},
    {OP_MUL, "MUL", false},
    {OP_DIV, "DIV", false},
    {OP_EQ, "EQ", false},
    {OP_NEQ, "EQ", true},
    {OP_LT, "LT", false},
    {OP_LTE, "GT", true},
    {OP_GT, "GT", false},
    {OP_GTE, "LT", true},
};

static const BinOpInfo *find_bin_op(AstOpType op)
{
    for (size_t i = 0; i < sizeof(BIN_OPS) / sizeof(BIN_OPS[0]); i++)
    {
        if (BIN_OPS[i].op == op)
            return &BIN_OPS[i];
    }
    return NULL;
}

static bool write_result(char *result, size_t result_size, const char *value)
{
    int n = snprintf(result, result_size, "%s", value);
    return n >= 0 && (size_t)n < result_size;
}

static bool codegen_unary(
    Codegen *gen,
    AstNode *node,
    char *result,
    size_t result_size)
{
    if (node->data.UnaryOp.op != OP_UNARY_MINUS)
        return false;

    char operand[256];
    char temp[64];

    if (!codegen_expression(gen, node->data.UnaryOp.operand,
                            operand, sizeof(operand)))
        return false;

    if (!codegen_new_temp(gen, temp, sizeof(temp)))
        return false;

    fprintf(gen->out, "SUB %s int@0 %s\n", temp, operand);

    return write_result(result, result_size, temp);
}

static bool codegen_binary(
    Codegen *gen,
    AstNode *node,
    char *result,
    size_t result_size)
{
    const BinOpInfo *info = find_bin_op(node->data.BinOp.op);
    if (info == NULL)
        return false;

    char left[256];
    char right[256];
    char temp[64];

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

static bool codegen_expression(
    Codegen *gen,
    AstNode *node,
    char *result,
    size_t result_size)
{
    if (node == NULL)
        return false;

    switch (node->type)
    {
    case NODE_LITERAL:
        return codegen_literal(gen, node, result, result_size);

    case NODE_VAR_REF:
    {
        int n = snprintf(result, result_size, "GF@%s",
                         node->data.VarRef.name);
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
static bool format_result(size_t result_size, int n)
{
    return n >= 0 && (size_t)n < result_size;
}

static bool codegen_literal(
    Codegen *gen,
    AstNode *node,
    char *result,
    size_t result_size)
{
    (void)gen;

    switch (node->data.Literal.type)
    {
    case AST_TYPE_INT:
        return format_result(
            result_size,
            snprintf(result, result_size, "int@%lld",
                     (long long)node->data.Literal.int_val));

    case AST_TYPE_DOUBLE:
        return format_result(
            result_size,
            snprintf(result, result_size, "float@%a",
                     node->data.Literal.double_val));

    case AST_TYPE_BOOL:
        return format_result(
            result_size,
            snprintf(result, result_size, "bool@%s",
                     node->data.Literal.int_val ? "true" : "false"));

    case AST_TYPE_STRING:
    {
        char escaped[4096];

        if (node->data.Literal.string_val == NULL ||
            !codegen_escape_string(node->data.Literal.string_val,
                                   escaped, sizeof(escaped)))
            return false;

        return format_result(
            result_size,
            snprintf(result, result_size, "string@%s", escaped));
    }

    default:
        return false;
    }
}
static bool codegen_var_decl(Codegen *gen, AstNode *node)
{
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

    char value[256];

    if (!codegen_expression(gen, expr, value, sizeof(value)))
        return false;

    return fprintf(gen->out, "MOVE GF@%s %s\n", name, value) >= 0;
}
static bool codegen_assign(Codegen *gen, AstNode *node)
{
    if (gen == NULL || node == NULL)
        return false;

    const char *name = node->data.Assign.name;
    AstNode *value_node = node->data.Assign.value;

    if (name == NULL || value_node == NULL)
        return false;

    char value[256];

    if (!codegen_expression(gen, value_node, value, sizeof(value)))
        return false;

    return fprintf(gen->out, "MOVE GF@%s %s\n", name, value) > 0;
}
static bool codegen_block(Codegen *gen, AstNode *node)
{
    if (gen == NULL || node == NULL || node->type != NODE_BLOCK)
        return false;

    AstNode **stmts = node->data.Block.stmts;
    int count = node->data.Block.stmts_count;

    for (int i = 0; i < count; i++)
    {
        if (!codegen_statement(gen, stmts[i]))
            return false;
    }

    return true;
}
static bool codegen_statement(Codegen *gen, AstNode *node)
{
    if (gen == NULL || node == NULL)
        return false;

    switch (node->type)
    {
    case NODE_VAR_DECL:
        return codegen_var_decl(gen, node);

    case NODE_ASSIGN:
        return codegen_assign(gen, node);

    case NODE_BLOCK:
        return codegen_block(gen, node);

    default:
        return false;
    }
}
