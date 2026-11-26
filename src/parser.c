/**
 * @file parser.c
 * @brief Syntaktický analyzátor pro jazyk IFJ26
 *
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Autori:
 *   - xprocht00 (Tomáš Procházka)
 */

#include "parser.h"
#include "expr.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static AstNode *parse_program(Parser *p);
static AstNode *parse_func_def(Parser *p);
static AstNode *parse_param(Parser *p);
static AstNode *parse_block(Parser *p);
static AstNode *parse_statement(Parser *p);
static AstNode *parse_var_decl(Parser *p, bool is_mutable);
static AstNode *parse_assign(Parser *p);
static AstNode *parse_func_call(Parser *p, const char *func_name, int line);
static AstNode *parse_if_stmt(Parser *p);
static AstNode *parse_while_stmt(Parser *p);
static AstNode *parse_return_stmt(Parser *p);
static AstDataType parse_type(Parser *p);

// pomocná funkce na kopírovaní názvů
static char *str_duplicate(const char *s) {
    if (!s)
        return NULL;
    size_t lenght = strlen(s) + 1;
    char *copy = (char *)malloc(lenght);
    if (copy)
        memcpy(copy, s, lenght);
    return copy;
}

void parser_error(Parser *parser, int err_code, const char *msg) {
    if (!parser)
        return;
    if (parser->error_code == 0) {
        parser->error_code = err_code;
        fprintf(stderr, "Error %d, radek %d: %s (nalezeno %s)\n", err_code, parser->current.line,
                msg, token_type_to_string(parser->current.type));
    }
}

bool parser_init(Parser *parser, FILE *source) {
    if (!parser || !source)
        return false;
    memset(parser, 0, sizeof(Parser));
    parser->has_peek = false;
    parser->error_code = 0;

    // inicializace scanneru a načtení prvního tokenu
    scanner_init(source);
    parser->current = get_next_token();
    if (parser->current.type == TOKEN_ERROR) {
        parser_error(parser, 1, "Lexikalni chyba na zacatku souboru");
        return false;
    }
    return true;
}

void parser_free(Parser *parser) {
    if (!parser)
        return;
    token_free(&parser->current);
    if (parser->has_peek) {
        token_free(&parser->peek);
        parser->has_peek = false;
    }
}

bool parser_advance(Parser *parser) {
    if (!parser || parser->error_code != 0)
        return false;

    token_free(&parser->current);

    if (parser->has_peek) {
        parser->current = parser->peek;
        parser->has_peek = false;

        if (parser->current.type == TOKEN_ERROR) {
            parser_error(parser, 1, "Lexikalni chyba pri cteni tokenu");
            return false;
        }
        return true;
    }

    parser->current = get_next_token();
    if (parser->current.type == TOKEN_ERROR) {
        parser_error(parser, 1, "Lexikalni chyba pri cteni tokenu");
        return false;
    }
    return true;
}

// Ověří ukončení příkazu
static bool expect_endof_stmt(Parser *parser, const char *err_msg) {
    if (!parser || !err_msg)
        return false;

    if (parser_check(parser, TOKEN_NEWLINE) || parser_check(parser, TOKEN_SEMICOLON)) {
        return parser_advance(parser);
    }
    if (parser_check(parser, TOKEN_DEDENT) || parser_check(parser, TOKEN_EOF)) {
        return true;
    }

    parser_error(parser, 2, err_msg);
    return false;
}

void parser_skip(Parser *parser) {
    while (parser && parser->error_code == 0 && parser_check(parser, TOKEN_NEWLINE)) {
        parser_advance(parser);
    }
}

void parser_skip_block(Parser *parser) {
    while (parser && parser->error_code == 0 &&
           (parser_check(parser, TOKEN_NEWLINE) || parser_check(parser, TOKEN_SEMICOLON))) {
        parser_advance(parser);
    }
}

const Token *parser_peek(Parser *parser) {
    if (!parser)
        return NULL;
    if (!parser->has_peek) {
        parser->peek = get_next_token();
        if (parser->peek.type == TOKEN_ERROR) {
            parser_error(parser, 1, "Lexikalni chyba pri parser_peek");
        }
        parser->has_peek = true;
    }
    return &parser->peek;
}

bool parser_check(const Parser *parser, TokenType expected_type) {
    if (!parser)
        return false;
    return parser->current.type == expected_type;
}

// kontroluje TOKEN a posouvá dál
bool parser_expect(Parser *parser, TokenType expected_type, const char *err_msg) {
    if (!parser || parser->error_code != 0)
        return false;

    if (parser->current.type == expected_type) {
        return parser_advance(parser);
    }
    parser_error(parser, 2, err_msg ? err_msg : "Neocekavany token");
    return false;
}

int parser_funguj(Parser *parser, AstNode **ast) {
    if (!parser || !ast)
        return 99;
    *ast = NULL;

    if (parser->error_code != 0) {
        return parser->error_code;
    }

    AstNode *program = parse_program(parser);
    if (parser->error_code != 0 || !program) {
        ast_free(program);
        return (parser->error_code != 0) ? parser->error_code : 2;
    }

    *ast = program;
    return 0;
}

// ----------ZAČÁTEK ANALÝZY----------
// <program> :: ... "import" "ifj26" "." "*" NEWLINE
static AstNode *parse_program(Parser *parser) {
    // přeskočení bílých znaků
    parser_skip(parser);
    // "import"
    if (!parser_expect(parser, TOKEN_KW_IMPORT, "Ocekavame klicove slovo IMPORT na zacatku")) {
        return NULL;
    }
    // "ifj26"
    if (!parser_check(parser, TOKEN_IDENTIFIER) || !parser->current.attr.str_val ||
        strcmp(parser->current.attr.str_val, "ifj26") != 0) {
        parser_error(parser, 2, "Ocekavame identifikator ifj26 v prologu");
        return NULL;
    }
    parser_advance(parser);
    // "." "*" NEWLINE
    if (!parser_expect(parser, TOKEN_DOT, "Ocekavame tecku v prologu"))
        return NULL;
    if (!parser_expect(parser, TOKEN_MUL, "Ocekavame hvezdicku v prologu"))
        return NULL;
    if (!parser_expect(parser, TOKEN_NEWLINE, "Ocekavame konec radku v prologu"))
        return NULL;

    AstNode *program = ast_create_node(NODE_PROGRAM, parser->current.line);
    if (!program) {
        parser_error(parser, 99, "Nedostatek pameti pro NODE_PROGRAM");
        return NULL;
    }

    // SKIP BÍLÝCH ZNAKU
    parser_skip(parser);

    // <func_list> :: <func_def> <func_list> || $
    while (!parser_check(parser, TOKEN_EOF) && parser->error_code == 0) {
        AstNode *func = parse_func_def(parser);
        if (!func) {
            ast_free(program);
            return NULL;
        }
        if (!ast_program_add_func(program, func)) {
            ast_free(func);
            ast_free(program);
            parser_error(parser, 99, " Nedostatek pameti pri pridavani do AST");
            return NULL;
        }
        // SKIP BÍLÝCH ZNAKU
        parser_skip(parser);
    }

    if (parser->error_code != 0) {
        ast_free(program);
        return NULL;
    }

    return program;
}

// <func_def> :: [@ "main"] "def" ID "(" <params> ")" [ ":" <return_type> ]  "=" <func_body>
static AstNode *parse_func_def(Parser *parser) {
    // inicializace základni funkce
    int line = parser->current.line;
    bool is_main = false;

    // je to main?
    if (parser_check(parser, TOKEN_AT)) {
        parser_advance(parser);
        if (!parser_check(parser, TOKEN_IDENTIFIER) || !parser->current.attr.str_val ||
            strcmp(parser->current.attr.str_val, "main") != 0) {
            parser_error(parser, 2, "Ocekavano main za @");
            return NULL;
        }
        is_main = true;
        parser_advance(parser);
        // SKIP BÍLÝCH ZNAKU
        parser_skip(parser);
    }
    // "def"
    if (!parser_expect(parser, TOKEN_KW_DEF, "Ocekavana definice funkce 'def'"))
        return NULL;
    // ID
    if (!parser_check(parser, TOKEN_IDENTIFIER)) {
        parser_error(parser, 2, "Ocekavany nazev definice funkce za 'def'");
        return NULL;
    }

    // vytvoření uzlu funkce
    AstNode *func = ast_create_node(NODE_FUNC_DEF, line);
    if (!func) {
        parser_error(parser, 99, "Nedostatek pameti pro NODE_FUNC_DEF");
        return NULL;
    }
    func->data.FuncDef.is_main = is_main;
    func->data.FuncDef.return_type = AST_TYPE_UNKNOWN;
    func->data.FuncDef.name = str_duplicate(parser->current.attr.str_val);
    if (!func->data.FuncDef.name) {
        ast_free(func);
        parser_error(parser, 99, "Nedostatek mista pro jmeno funkce");
        return NULL;
    }

    parser_advance(parser);
    // "("
    if (!parser_expect(parser, TOKEN_LPAREN, "Ocekavana ( za nazvem funkce")) {
        ast_free(func);
        return NULL;
    }

    // ")" nebo <params>
    if (!parser_check(parser, TOKEN_RPAREN)) {
        // máme parametry
        while (parser->error_code == 0) {
            AstNode *param = parse_param(parser);
            if (!param || !ast_func_add_param(func, param)) {
                ast_free(param);
                ast_free(func);
                return NULL;
            }
            if (parser_check(parser, TOKEN_COMMA)) { // koncová čárka nebo pokračování params
                int comma_line = parser->current.line;
                parser_advance(parser);
                if (parser_check(parser, TOKEN_RPAREN)) {
                    if (parser->current.line == comma_line) {
                        parser_error(parser, 2,
                                     "Koncova carka neni povolena na stejnem radku jako ')'");
                        ast_free(func);
                        return NULL;
                    }
                    break;
                }
            } else {
                break;
            }
        }
    }

    // ")"
    if (!parser_expect(parser, TOKEN_RPAREN, "Ocekavana ) za parametry")) {
        ast_free(func);
        return NULL;
    }

    // máme ":" ? pokud ano <return_type>
    if (parser_check(parser, TOKEN_COLON)) {
        parser_advance(parser);
        func->data.FuncDef.return_type = parse_type(parser);
        if (parser->error_code != 0) {
            ast_free(func);
            return NULL;
        }
    }

    // "="
    if (!parser_expect(parser, TOKEN_ASSIGN, "Ocekavano '=' v hlavicce funkce")) {
        ast_free(func);
        return NULL;
    }

    // jedno nebo víceřadkový tvar funkce
    if (parser_check(parser, TOKEN_NEWLINE)) {
        parser_advance(parser);
        func->data.FuncDef.body = parse_block(parser);
        if (!func->data.FuncDef.body) {
            ast_free(func);
            return NULL;
        }
    } else { // jednoradkova
        int expr_line = parser->current.line;
        AstNode *expr = parse_expr(parser);
        if (!expr) {
            ast_free(func);
            return NULL;
        }

        AstNode *ret = ast_create_node(NODE_RETURN, expr_line);
        AstNode *blk = ast_create_node(NODE_BLOCK, expr_line);
        if (!ret || !blk) {
            ast_free(expr);
            ast_free(ret);
            ast_free(blk);
            ast_free(func);
            parser_error(parser, 99, "Nedostatek pameti pro telo funkce");
            return NULL;
        }
        ret->data.ReturnStmt.expr = expr;
        ast_block_add_stmt(blk, ret);
        func->data.FuncDef.body = blk;

        if (!expect_endof_stmt(parser, "Ocekavan konec radku za jednoradkovou funkci")) {
            ast_free(func);
            return NULL;
        }
    }
    return func;
}

// <params> :: <param> <params_c>
// <params_c> :: , <param> <params_c>
// <param> :: id: <type>
static AstNode *parse_param(Parser *parser) {
    if (!parser_check(parser, TOKEN_IDENTIFIER)) {
        parser_error(parser, 2, "Ocekavan nazev parametru");
        return NULL;
    }

    AstNode *param = ast_create_node(NODE_PARAM, parser->current.line);
    if (!param) {
        parser_error(parser, 99, "Nedostatek pameti pro NODE_PARAM");
        return NULL;
    }
    param->data.Param.name = str_duplicate(parser->current.attr.str_val);
    if (!param->data.Param.name) {
        ast_free(param);
        parser_error(parser, 99, "Nedostatek pameti pro nazev parametru");
        return NULL;
    }
    parser_advance(parser);
    // ":"
    if (!parser_expect(parser, TOKEN_COLON, "Ocekavana : po identifikatoru")) {
        ast_free(param);
        return NULL;
    }

    param->data.Param.type = parse_type(parser);
    if (parser->error_code != 0) {
        ast_free(param);
        return NULL;
    }

    return param;
}

// <block> :: INDENT <stmt> <stmt_list> DEDENT
static AstNode *parse_block(Parser *parser) {
    // SKIP BÍLÝCH ZNAKŮ
    parser_skip(parser);
    int line = parser->current.line;
    if (!parser_expect(parser, TOKEN_INDENT, "Ocekavano odsazeni INDENT")) {
        return NULL;
    }

    AstNode *block = ast_create_node(NODE_BLOCK, line);
    if (!block) {
        parser_error(parser, 99, "Nedostatek pameti pro NODE_BLOCK");
        return NULL;
    }

    // SKIP BÍLÝCH ZNAKŮ a středníky
    parser_skip_block(parser);
    // je tam něco?
    if (parser_check(parser, TOKEN_DEDENT) || parser_check(parser, TOKEN_EOF)) {
        parser_error(parser, 2, "Odsazeny blok nesmi byt prazdny");
        ast_free(block);
        return NULL;
    }

    // dokud jsme v těle funkce , <stmt_list>
    while (!parser_check(parser, TOKEN_DEDENT) && !parser_check(parser, TOKEN_EOF) &&
           parser->error_code == 0) {
        AstNode *stmt = parse_statement(parser);
        if (!stmt) {
            ast_free(block);
            return NULL;
        }
        if (!ast_block_add_stmt(block, stmt)) {
            ast_free(stmt);
            ast_free(block);
            parser_error(parser, 99, "Nedostatek pameti pro pridani prikazu do bloku");
            return NULL;
        }
        // SKIP BÍLÝCH ZNAKŮ a středníků
        parser_skip_block(parser);
    }

    if (!parser_expect(parser, TOKEN_DEDENT, "Ocekavano ukonceni bloku DEDENTEM")) {
        ast_free(block);
        return NULL;
    }

    return block;
}

// <stmt> :: <var_decl> || <if_stmt> || <while_stmt> || <return_stmt> || <id_stmt>   <stmt_list>
static AstNode *parse_statement(Parser *parser) {
    switch (parser->current.type) {
    case TOKEN_KW_VAL:
        return parse_var_decl(parser, false);
    case TOKEN_KW_VAR:
        return parse_var_decl(parser, true);
    case TOKEN_KW_IF:
        return parse_if_stmt(parser);
    case TOKEN_KW_WHILE:
        return parse_while_stmt(parser);
    case TOKEN_KW_RETURN:
        return parse_return_stmt(parser);
    case TOKEN_IDENTIFIER: {
        const Token *next = parser_peek(parser);
        if (parser->error_code != 0)
            return NULL;
        if (next && next->type == TOKEN_ASSIGN) {
            return parse_assign(parser);
        }
        // výraz | volání funkce
        AstNode *expr = parse_expr(parser);
        if (!expr)
            return NULL;
        if (!expect_endof_stmt(parser, "Ocekavan konec radku za vyrazem")) {
            ast_free(expr);
            return NULL;
        }
        return expr;
    }
    case TOKEN_LPAREN:
    case TOKEN_INT_LITERAL:
    case TOKEN_DOUBLE_LITERAL:
    case TOKEN_STRING_LITERAL:
    case TOKEN_KW_TRUE:
    case TOKEN_KW_FALSE:
    case TOKEN_MINUS:
    case TOKEN_NOT: {
        AstNode *expr = parse_expr(parser);
        if (!expr)
            return NULL;
        if (!expect_endof_stmt(parser, "Ocekavan konec radku za vyrazem")) {
            ast_free(expr);
            return NULL;
        }
        return expr;
    }
    default:
        parser_error(parser, 2, "Neocekavany zacatek prikazu");
        return NULL;
    }
}

// <var_decl> :: val/var ID <return_type> = <expr>
static AstNode *parse_var_decl(Parser *parser, bool is_mutable) {
    int line = parser->current.line;
    parser_advance(parser);

    // ID
    if (!parser_check(parser, TOKEN_IDENTIFIER)) {
        parser_error(parser, 2, "Ocekavame nazev promenne za val/var");
        return NULL;
    }
    // inicializace
    AstNode *decl = ast_create_node(NODE_VAR_DECL, line);
    if (!decl) {
        parser_error(parser, 99, "Nedostatek pameti pro NODE_VAR_DECL");
        return NULL;
    }
    decl->data.VarDecl.is_mutable = is_mutable;
    decl->data.VarDecl.declared_type = AST_TYPE_UNKNOWN;
    decl->data.VarDecl.name = str_duplicate(parser->current.attr.str_val);
    if (!decl->data.VarDecl.name) {
        ast_free(decl);
        parser_error(parser, 99, "Nedostatek pameti pro nazev promenne");
        return NULL;
    }
    parser_advance(parser);

    // [: <return_type>]
    if (parser_check(parser, TOKEN_COLON)) {
        parser_advance(parser);
        decl->data.VarDecl.declared_type = parse_type(parser);
        if (parser->error_code != 0) {
            ast_free(decl);
            return NULL;
        }
    }

    // "="
    if (!parser_expect(parser, TOKEN_ASSIGN, "Ocekavane '=' pri inicializaci promenne")) {
        ast_free(decl);
        return NULL;
    }

    decl->data.VarDecl.expr = parse_expr(parser);
    if (!decl->data.VarDecl.expr) {
        ast_free(decl);
        return NULL;
    }

    if (!expect_endof_stmt(parser, "Ocekavan konec radku po deklaraci promenne")) {
        ast_free(decl);
        return NULL;
    }
    return decl;
}

// ID = <expr>
static AstNode *parse_assign(Parser *parser) {
    int line = parser->current.line;
    char *id_name = str_duplicate(parser->current.attr.str_val);
    if (!id_name) {
        parser_error(parser, 99, "Nedostatek pameti pro nazev identifikatoru");
        return NULL;
    }
    parser_advance(parser);

    // =
    if (!parser_expect(parser, TOKEN_ASSIGN, "Ocekavano '=' pri prirazeni")) {
        free(id_name);
        return NULL;
    }

    AstNode *assign = ast_create_node(NODE_ASSIGN, line);
    if (!assign) {
        free(id_name);
        parser_error(parser, 99, "Nedostatek pameti pro NODE_ASSIGN");
        return NULL;
    }
    assign->data.Assign.name = id_name;
    assign->data.Assign.value = parse_expr(parser);
    if (!assign->data.Assign.value) {
        ast_free(assign);
        return NULL;
    }
    if (!expect_endof_stmt(parser, "Ocekavan konec radku za prirazenim")) {
        ast_free(assign);
        return NULL;
    }
    return assign;
}

// ID "(" <args> ")"
// <args> :: <expr> <args_c>
// <args_c> :: , <expr> <args_c> || $
static AstNode *parse_func_call(Parser *parser, const char *func_name, int line) {
    if (!parser_expect(parser, TOKEN_LPAREN, "Ocekavame '(' pri volani funkce"))
        return NULL;

    AstNode *call = ast_create_node(NODE_FUNC_CALL, line);
    if (!call) {
        parser_error(parser, 99, "Nedostatek pameti pro NODE_FUNC_CALL");
        return NULL;
    }
    call->data.FuncCall.func_name = str_duplicate(func_name);
    if (!call->data.FuncCall.func_name) {
        ast_free(call);
        parser_error(parser, 99, "Nedostatek pameti pro nazev volane funkce");
        return NULL;
    }

    if (!parser_check(parser, TOKEN_RPAREN)) {
        while (parser->error_code == 0) {
            AstNode *arg = parse_expr(parser);
            if (!arg || !ast_fcall_add_arg(call, arg)) {
                ast_free(arg);
                ast_free(call);
                return NULL;
            }
            if (parser_check(parser, TOKEN_COMMA)) {
                parser_advance(parser);
            } else {
                break;
            }
        }
    }

    if (!parser_expect(parser, TOKEN_RPAREN, "Ocekavama ')' za argumenty")) {
        ast_free(call);
        return NULL;
    }

    return call;
}

// <if_stmt> :: if <expr> then NEWLINE <block> else NEWLINE <block>
static AstNode *parse_if_stmt(Parser *parser) {
    int line = parser->current.line;
    parser_advance(parser);

    AstNode *if_node = ast_create_node(NODE_IF, line);
    if (!if_node) {
        parser_error(parser, 99, "Nedostatek pameti pro NODE_IF");
        return NULL;
    }

    // <expr>
    if_node->data.IfStmt.cond = parse_expr(parser);
    if (!if_node->data.IfStmt.cond) {
        ast_free(if_node);
        return NULL;
    }

    // then
    if (!parser_expect(parser, TOKEN_KW_THEN, "Ocekevano klicove slovo then za podminkou")) {
        ast_free(if_node);
        return NULL;
    }

    // NEWLINE
    if (!parser_expect(parser, TOKEN_NEWLINE, "Ocekevame konec radku po then")) {
        ast_free(if_node);
        return NULL;
    }

    // <block>
    if_node->data.IfStmt.then_block = parse_block(parser);
    if (!if_node->data.IfStmt.then_block) {
        ast_free(if_node);
        return NULL;
    }

    // SKIP BÍLÝCH ZNAKŮ
    parser_skip(parser);

    // else
    if (!parser_expect(parser, TOKEN_KW_ELSE, "Ocekevame klicove slovo else")) {
        ast_free(if_node);
        return NULL;
    }

    // NEWLINE
    if (!parser_expect(parser, TOKEN_NEWLINE, "Ocekevame konec radku po else")) {
        ast_free(if_node);
        return NULL;
    }

    // <block>
    if_node->data.IfStmt.else_block = parse_block(parser);
    if (!if_node->data.IfStmt.else_block) {
        ast_free(if_node);
        return NULL;
    }

    return if_node;
}

// <while_stmt> :: while <expr> do NEWLINE <block>
static AstNode *parse_while_stmt(Parser *parser) {
    int line = parser->current.line;
    parser_advance(parser);

    AstNode *while_node = ast_create_node(NODE_WHILE, line);
    if (!while_node) {
        parser_error(parser, 99, "Nedostatek pameti pro NODE_WHILE");
        return NULL;
    }

    while_node->data.WhileStmt.cond = parse_expr(parser);
    if (!while_node->data.WhileStmt.cond) {
        ast_free(while_node);
        return NULL;
    }
    // do
    if (!parser_expect(parser, TOKEN_KW_DO, "Ocekavame klicove slovo 'DO'")) {
        ast_free(while_node);
        return NULL;
    }
    // NEWLINE
    if (!parser_expect(parser, TOKEN_NEWLINE, "Ocekavame konec radku po 'DO'")) {
        ast_free(while_node);
        return NULL;
    }

    // <block>
    while_node->data.WhileStmt.body = parse_block(parser);
    if (!while_node->data.WhileStmt.body) {
        ast_free(while_node);
        return NULL;
    }

    return while_node;
}

// <return_stmt> :: return NEWLINE || return <expr> NEWLINE
static AstNode *parse_return_stmt(Parser *parser) {
    int line = parser->current.line;
    parser_advance(parser);

    AstNode *ret = ast_create_node(NODE_RETURN, line);
    if (!ret) {
        parser_error(parser, 99, "Nedostatek pameti pro NODE_RETURN");
        return NULL;
    }

    // <expr>?
    if (!parser_check(parser, TOKEN_NEWLINE) && !parser_check(parser, TOKEN_DEDENT) &&
        !parser_check(parser, TOKEN_EOF) && !parser_check(parser, TOKEN_SEMICOLON)) {
        ret->data.ReturnStmt.expr = parse_expr(parser);
        if (!ret->data.ReturnStmt.expr) {
            ast_free(ret);
            return NULL;
        }
    }
    // NEWLINE
    if (!expect_endof_stmt(parser, "Ocekavan konec radku za prikazem 'return'")) {
        ast_free(ret);
        return NULL;
    }
    return ret;
}

// <type> :: TYPE
static AstDataType parse_type(Parser *parser) {
    AstDataType type = AST_TYPE_UNKNOWN;
    switch (parser->current.type) {
    case TOKEN_KW_INT:
        type = AST_TYPE_INT;
        break;
    case TOKEN_KW_DOUBLE:
        type = AST_TYPE_DOUBLE;
        break;
    case TOKEN_KW_STRING:
        type = AST_TYPE_STRING;
        break;
    case TOKEN_KW_UNIT:
        type = AST_TYPE_UNIT;
        break;
    case TOKEN_KW_BOOLEAN:
        type = AST_TYPE_BOOL;
        break; // rozsireni
    default:
        parser_error(parser, 2, "Ocekavame datovy typ(int,double,string,unit nebo bool)");
        return AST_TYPE_UNKNOWN;
    }
    parser_advance(parser);
    return type;
}