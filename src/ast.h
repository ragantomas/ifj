/**
 * @file ast.h
 * @brief Rozhraní pro abstraktní syntaktický strom pro jazyk IFJ26
 *
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Autori:
 *   - xprocht00 (Tomáš Procházka)
 */

#ifndef AST_H
#define AST_H

#include <stdbool.h>

// datove typy
typedef enum {
    AST_TYPE_UNKNOWN,
    AST_TYPE_INT,
    AST_TYPE_DOUBLE,
    AST_TYPE_STRING,
    AST_TYPE_UNIT,
    AST_TYPE_BOOL // dostupný až v rozšíření BOOLTHEN, check soubor jestli implementováno
} AstDataType;

// typy uzlů AST
typedef enum {
    NODE_PROGRAM,   // kořen
    NODE_FUNC_DEF,  // definice funkce
    NODE_PARAM,     // parametr
    NODE_BLOCK,     // odsazený blok příkazů
    NODE_VAR_DECL,  // definice nové proměnné
    NODE_ASSIGN,    // přiřazení hodnoty do proměnné
    NODE_IF,        // podmínka if
    NODE_WHILE,     // cyklus while
    NODE_RETURN,    // návrat z funkce
    NODE_FUNC_CALL, // volání funkce
    NODE_BIN_OP,    // binární operace
    NODE_UNARY_OP,  // unární operace
    NODE_LITERAL,   // konstanta
    NODE_VAR_REF    // odkaz na proměnnou
} AstNodeType;

// typy operátorů
typedef enum {
    OP_ADD,
    OP_SUB,
    OP_MUL,
    OP_DIV,
    OP_EQ,
    OP_NEQ,
    OP_LT,          // <
    OP_LTE,         // <=
    OP_GT,          // >
    OP_GTE,         // >=
    OP_UNARY_MINUS, // unarni
    OP_OR,          // ||
    OP_AND,         // &&
    OP_NOT          // !
} AstOpType;

typedef struct AstNode AstNode;

struct AstNode {
    AstNodeType type;
    int line; // číslo řádku ve zdrojovem kodu, pro hlášení chyb

    union {
        // NODE_PROGRAM
        struct {
            AstNode **functions;
            int func_count;
            int func_capacity;
        } Program;

        // NODE_FUNC_DEF
        struct {
            char *name;
            bool is_main;
            AstNode **params; // pole uzlů NODE_PARAM
            int param_count;
            int param_capacity;
            AstDataType return_type;
            AstNode *body; // vždy NODE_BLOCK
        } FuncDef;

        // NODE_PARAM
        struct {
            char *name;
            AstDataType type;
        } Param;

        // NODE_BLOCK
        struct {
            AstNode **stmts;
            int stmts_count;
            int stmts_capacity;
        } Block;

        // NODE_VAR_DECL
        struct {
            char *name;
            bool is_mutable; // true = var, false = val
            AstDataType declared_type;
            AstNode *expr;
        } VarDecl;

        // NODE_ASSIGN
        struct {
            char *name;
            AstNode *value;
        } Assign;

        // NODE_IF
        struct {
            AstNode *cond;
            AstNode *then_block;
            AstNode *else_block;
        } IfStmt;

        // NODE_WHILE
        struct {
            AstNode *cond;
            AstNode *body;
        } WhileStmt;

        // NODE_RETURN
        struct {
            AstNode *expr;
        } ReturnStmt;

        // NODE_FUNC_CALL
        struct {
            char *func_name;
            AstNode **args;
            int arg_count;
            int arg_capacity;
        } FuncCall;

        // NODE_BIN_OP
        struct {
            AstOpType op;
            AstNode *left;
            AstNode *right;
        } BinOp;

        // NODE_UNARY_OP
        struct {
            AstOpType op;
            AstNode *operand;
        } UnaryOp;

        // NODE_LITERAL
        struct {
            AstDataType type;
            long long int_val;
            double double_val;
            char *string_val;
            bool bool_val;
        } Literal;

        // NODE_VAR_REF
        struct {
            char *name;
        } VarRef;
    } data;
};

// vytvoří nový uzel AST
AstNode *ast_create_node(AstNodeType type, int line);
// uvolnění stromu
void ast_free(AstNode *node);

// přidání funkce do dyn. pole pod NODE_PROGRAM
bool ast_program_add_func(AstNode *prog, AstNode *func);

// přidání parametru do func_def
bool ast_func_add_param(AstNode *func, AstNode *param);

// přidání statementu do bloku
bool ast_block_add_stmt(AstNode *block, AstNode *stmt);

// přidání argumentu do func_call
bool ast_fcall_add_arg(AstNode *fcall, AstNode *arg);
#endif // AST_H