/**
 * @file scanner.c
 * @brief Lexikalni analyzator pro IFJ26 
 *
 * Projekt: Implementace prekladace imperativniho jazyka IFJ26
 * Autor: xnaumem00 (Mariia Naumenko)
 */

#include "scanner.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int current_line = 1;

typedef struct {
    char *str;
    size_t length;
    size_t capacity;
} DynamicString;

static bool dstr_init(DynamicString *s) {
    s->capacity = 16;
    s->length = 0;
    s->str = malloc(s->capacity);
    if (!s->str) return false;

    s->str[0] = '\0';
    return true;
}

static bool dstr_add_char(DynamicString *s, char c) {
    if (s->length + 1 >= s->capacity) {
        s->capacity *= 2;
        char *new_str = realloc(s->str, s->capacity);
        if (!new_str) return false;

        s->str = new_str;
    }

    s->str[s->length++] = c;
    s->str[s->length] = '\0';
    return true;
}

static void dstr_free(DynamicString *s) {
    if (s->str) {
        free(s->str);
        s->str = NULL;
    }
    s->length = 0;
    s->capacity = 0;
}

Token get_next_token(void) {
    Token token;
    token.attr.str_val = NULL;
    token.line = current_line;
    int c;

    while (1) {
        c = getchar();

        if (c == ' ' || c == '\t' || c == '\r') continue;

        if (c == '\n') {
            current_line++;
            token.line = current_line;
            continue;
        }

        // Komentare
        if (c == '/') {
            int next = getchar();

            if (next == '/') {
                while ((c = getchar()) != EOF && c != '\n')
                    ;

                if (c == '\n') {
                    current_line++;
                    token.line = current_line;
                }

                continue;
            } else if (next == '*') {
                int nest_level = 1;

                while (nest_level > 0) {
                    c = getchar();

                    if (c == EOF) {
                        token.type = TOKEN_ERROR;
                        return token;
                    }

                    if (c == '\n') {
                        current_line++;
                    } else if (c == '/') {
                        int c2 = getchar();
                        if (c2 == '*') nest_level++;
                        else ungetc(c2, stdin);
                    } else if (c == '*') {
                        int c2 = getchar();
                        if (c2 == '/') nest_level--;
                        else ungetc(c2, stdin);
                    }
                }

                continue;
            } else {
                ungetc(next, stdin);
                token.type = TOKEN_DIV;
                return token;
            }
        }

        if (c == EOF) {
            token.type = TOKEN_EOF;
            return token;
        }

        // Retezcove literaly
        if (c == '"') {
            DynamicString ds;
            dstr_init(&ds);

            int p1 = getchar();
            int p2 = getchar();

            if (p1 == '"' && p2 == '"') {
                while (1) {
                    c = getchar();

                    if (c == EOF) {
                        dstr_free(&ds);
                        token.type = TOKEN_ERROR;
                        return token;
                    }

                    if (c == '\n') current_line++;

                    if (c == '"') {
                        int q2 = getchar();
                        int q3 = getchar();

                        if (q2 == '"' && q3 == '"') break;

                        ungetc(q3, stdin);
                        ungetc(q2, stdin);
                    }

                    dstr_add_char(&ds, c);
                }
            } else {
                ungetc(p2, stdin);
                ungetc(p1, stdin);

                while ((c = getchar()) != EOF && c != '"' && c != '\n') {
                    if (c == '\\') {
                        int esc = getchar();

                        if (esc == 'n') dstr_add_char(&ds, '\n');
                        else if (esc == 't') dstr_add_char(&ds, '\t');
                        else if (esc == '"') dstr_add_char(&ds, '"');
                        else if (esc == '\\') dstr_add_char(&ds, '\\');
                        else dstr_add_char(&ds, esc);
                    } else {
                        dstr_add_char(&ds, c);
                    }
                }

                if (c != '"') {
                    dstr_free(&ds);
                    token.type = TOKEN_ERROR;
                    return token;
                }
            }

            token.type = TOKEN_STRING_LITERAL;
            token.attr.str_val = ds.str;
            return token;
        }

        // Ciselne literaly
        if (isdigit(c)) {
            DynamicString ds;
            dstr_init(&ds);
            dstr_add_char(&ds, c);

            bool is_double = false;

            while ((c = getchar()) && (isdigit(c) || c == '_' || c == '.')) {
                if (c == '.') {
                    if (is_double) break; // Druha tecka nepatri k cislu
                    is_double = true;
                }
                if (c != '_') { // Podtrzítka pro oddeleni tisicu preskakujeme
                    dstr_add_char(&ds, c);
                }
            }
            ungetc(c, stdin);

            if (is_double) {
                token.type = TOKEN_DOUBLE_LITERAL;
                token.attr.double_val = atof(ds.str);
            } else {
                token.type = TOKEN_INT_LITERAL;
                token.attr.int_val = atol(ds.str);
            }

            dstr_free(&ds);
            return token;
        }

        // Operatory a relace
        if (c == '+') { token.type = TOKEN_PLUS; return token; }
        if (c == '-') { token.type = TOKEN_MINUS; return token; }
        if (c == '*') { token.type = TOKEN_MUL; return token; }

        if (c == '=') {
            int next = getchar();
            if (next == '=') { token.type = TOKEN_EQ; return token; }
            ungetc(next, stdin);
            token.type = TOKEN_ASSIGN;
            return token;
        }
        if (c == '!') {
            int next = getchar();
            if (next == '=') { token.type = TOKEN_NEQ; return token; }
            ungetc(next, stdin);
            token.type = TOKEN_ERROR;
            return token;
        }
        if (c == '<') {
            int next = getchar();
            if (next == '=') { token.type = TOKEN_LTE; return token; }
            ungetc(next, stdin);
            token.type = TOKEN_LT;
            return token;
        }
        if (c == '>') {
            int next = getchar();
            if (next == '=') { token.type = TOKEN_GTE; return token; }
            ungetc(next, stdin);
            token.type = TOKEN_GT;
            return token;
        }

        // Zavorky
        if (c == '(') { token.type = TOKEN_LPAREN; return token; }
        if (c == ')') { token.type = TOKEN_RPAREN; return token; }
        if (c == ':') { token.type = TOKEN_COLON; return token; }
        if (c == ',') { token.type = TOKEN_COMMA; return token; }
        if (c == ';') { token.type = TOKEN_SEMICOLON; return token; }
        if (c == '.') { token.type = TOKEN_DOT; return token; }

        // Identifikatory a klic slova
        if (isalpha(c) || c == '_') {
            DynamicString ds;
            dstr_init(&ds);
            dstr_add_char(&ds, c);

            while ((c = getchar()) && (isalnum(c) || c == '_')) {
                dstr_add_char(&ds, c);
            }

            ungetc(c, stdin);

            if (strcmp(ds.str, "def") == 0) token.type = TOKEN_KW_DEF;
            else if (strcmp(ds.str, "val") == 0) token.type = TOKEN_KW_VAL;
            else if (strcmp(ds.str, "var") == 0) token.type = TOKEN_KW_VAR;
            else if (strcmp(ds.str, "if") == 0) token.type = TOKEN_KW_IF;
            else if (strcmp(ds.str, "else") == 0) token.type = TOKEN_KW_ELSE;
            else if (strcmp(ds.str, "while") == 0) token.type = TOKEN_KW_WHILE;
            else if (strcmp(ds.str, "return") == 0) token.type = TOKEN_KW_RETURN;
            else {
                token.type = TOKEN_IDENTIFIER;
                token.attr.str_val = ds.str;
                return token;
            }

            dstr_free(&ds);
            return token;
        }

        token.type = TOKEN_ERROR;
        return token;
    }
}