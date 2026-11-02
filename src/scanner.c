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

// zasobnik pro odsazeni (INDENT/DEDENT)
#define MAX_INDENT_LEVELS 100
static int indent_stack[MAX_INDENT_LEVELS] = {0};
static int indent_top = 0;
static int pending_dedents = 0;
static bool start_of_line = true;

// vyhodi chybu a ukoncí program s koded 1 podle zadani
static void lex_error(const char *msg) {
    fprintf(stderr, "Lexikalni chyba na radku %d: %s\n", current_line, msg);
    exit(1);
}

typedef struct {
    char *str;
    size_t length;
    size_t capacity;
} DynamicString;

static bool dstr_init(DynamicString *s) {
    s->capacity = 16;
    s->length = 0;
    s->str = malloc(s->capacity);
    if (!s->str)
        return false;

    s->str[0] = '\0';
    return true;
}

static bool dstr_add_char(DynamicString *s, char c) {
    if (s->length + 1 >= s->capacity) {
        s->capacity *= 2;
        char *new_str = realloc(s->str, s->capacity);
        if (!new_str)
            return false;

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

    // pro nedoresene DEDENTy z minula
    if (pending_dedents > 0) {
        pending_dedents--;
        token.type = TOKEN_DEDENT;
        return token;
    }

    int c;

    while (1) {
        // pocitani mezer na zacatku radku pro odsazeni
        if (start_of_line) {
            int spaces = 0;

            while ((c = getchar()) != EOF) {
                if (c == ' ') {
                    spaces++;
                } else if (c == '\t') {
                    // tabulátor na zacatku radku je chyba
                    lex_error("Tabulator na zacatku radku neni povolen");
                } else {
                    break;
                }
            }

            if (c == '\n') {
                current_line++;
                continue; // prazdne radky preskakujeme
            }

            if (c == EOF) {
                // dojedeme pripadne DEDENTy na konci souboru
                if (indent_top > 0) {
                    pending_dedents = indent_top - 1;
                    indent_top = 0;
                    token.type = TOKEN_DEDENT;
                    return token;
                }
                token.type = TOKEN_EOF;
                return token;
            }

            ungetc(c, stdin);
            start_of_line = false;

            int current_indent = indent_stack[indent_top];

            if (spaces > current_indent) {
                // vetsi odsazeni -> INDENT
                if (indent_top + 1 >= MAX_INDENT_LEVELS) {
                    lex_error("Prekrocena maximalni hloubka zanoreni");
                }
                indent_stack[++indent_top] = spaces;
                token.type = TOKEN_INDENT;
                return token;
            } else if (spaces < current_indent) {
                // mensi odsazeni -> DEDENT
                while (indent_top > 0 && indent_stack[indent_top] > spaces) {
                    indent_top--;
                    pending_dedents++;
                }

                if (indent_stack[indent_top] != spaces) {
                    lex_error("Nespravna uroveň odskoku (DEDENT nesouhlasi)");
                }

                pending_dedents--;
                token.type = TOKEN_DEDENT;
                return token;
            }
        }

        c = getchar();

        if (c == ' ' || c == '\r')
            continue;
        if (c == '\t')
            continue;

        if (c == '\n') {
            current_line++;
            start_of_line = true;
            token.type = TOKEN_NEWLINE;
            return token;
        }

        // komentare
        if (c == '/') {
            int next = getchar();

            if (next == '/') {
                while ((c = getchar()) != EOF && c != '\n')
                    ;

                if (c == '\n') {
                    current_line++;
                    start_of_line = true;
                    token.type = TOKEN_NEWLINE;
                    return token;
                }
                continue;
            } else if (next == '*') {
                int nest_level = 1;

                while (nest_level > 0) {
                    c = getchar();

                    if (c == EOF) {
                        lex_error("Neukonceny blokovy komentar");
                    }

                    if (c == '\n') {
                        current_line++;
                    } else if (c == '/') {
                        int c2 = getchar();
                        if (c2 == '*')
                            nest_level++;
                        else
                            ungetc(c2, stdin);
                    } else if (c == '*') {
                        int c2 = getchar();
                        if (c2 == '/')
                            nest_level--;
                        else
                            ungetc(c2, stdin);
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

        // retezcove literaly
        if (c == '"') {
            DynamicString ds;
            dstr_init(&ds);

            int p1 = getchar();
            int p2 = getchar();

            // viceradkovy retezec """
            if (p1 == '"' && p2 == '"') {
                while (1) {
                    c = getchar();

                    if (c == EOF) {
                        dstr_free(&ds);
                        lex_error("Neukonceny viceradkovy retezec");
                    }

                    if (c == '\n')
                        current_line++;

                    if (c == '"') {
                        int q2 = getchar();
                        int q3 = getchar();

                        if (q2 == '"' && q3 == '"')
                            break;

                        ungetc(q3, stdin);
                        ungetc(q2, stdin);
                    }

                    dstr_add_char(&ds, c);
                }
            } else {
                // obyc retezec na jednom radku
                ungetc(p2, stdin);
                ungetc(p1, stdin);

                while ((c = getchar()) != EOF && c != '"' && c != '\n') {
                    if (c == '\\') {
                        int esc = getchar();

                        if (esc == 'n')
                            dstr_add_char(&ds, '\n');
                        else if (esc == 't')
                            dstr_add_char(&ds, '\t');
                        else if (esc == '"')
                            dstr_add_char(&ds, '"');
                        else if (esc == '\\')
                            dstr_add_char(&ds, '\\');
                        else {
                            dstr_free(&ds);
                            lex_error("Neplatna escape sekvence");
                        }
                    } else {
                        dstr_add_char(&ds, c);
                    }
                }

                if (c != '"') {
                    dstr_free(&ds);
                    lex_error("Neukonceny retezec na radku");
                }
            }

            token.type = TOKEN_STRING_LITERAL;
            token.attr.str_val = ds.str;
            return token;
        }

        // ciselne literaly
        if (isdigit(c)) {
            DynamicString ds;
            dstr_init(&ds);
            dstr_add_char(&ds, c);

            bool is_double = false;

            while ((c = getchar()) && (isdigit(c) || c == '_' || c == '.')) {
                if (c == '.') {
                    if (is_double)
                        break;
                    is_double = true;
                }
                if (c != '_') {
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

        // operatory a relace
        if (c == '+') {
            token.type = TOKEN_PLUS;
            return token;
        }
        if (c == '-') {
            token.type = TOKEN_MINUS;
            return token;
        }
        if (c == '*') {
            token.type = TOKEN_MUL;
            return token;
        }

        if (c == '=') {
            int next = getchar();
            if (next == '=') {
                token.type = TOKEN_EQ;
                return token;
            }
            ungetc(next, stdin);
            token.type = TOKEN_ASSIGN;
            return token;
        }
        if (c == '!') {
            int next = getchar();
            if (next == '=') {
                token.type = TOKEN_NEQ;
                return token;
            }
            ungetc(next, stdin);
            lex_error("Neplatny znak '!' bez '='");
        }
        if (c == '<') {
            int next = getchar();
            if (next == '=') {
                token.type = TOKEN_LTE;
                return token;
            }
            ungetc(next, stdin);
            token.type = TOKEN_LT;
            return token;
        }
        if (c == '>') {
            int next = getchar();
            if (next == '=') {
                token.type = TOKEN_GTE;
                return token;
            }
            ungetc(next, stdin);
            token.type = TOKEN_GT;
            return token;
        }

        // zavorky, interpunkce a zavinac
        if (c == '@') {
            token.type = TOKEN_AT;
            return token;
        }
        if (c == '(') {
            token.type = TOKEN_LPAREN;
            return token;
        }
        if (c == ')') {
            token.type = TOKEN_RPAREN;
            return token;
        }
        if (c == ':') {
            token.type = TOKEN_COLON;
            return token;
        }
        if (c == ',') {
            token.type = TOKEN_COMMA;
            return token;
        }
        if (c == ';') {
            token.type = TOKEN_SEMICOLON;
            return token;
        }
        if (c == '.') {
            token.type = TOKEN_DOT;
            return token;
        }

        // identifikatory a klicova slova
        if (isalpha(c) || c == '_') {
            DynamicString ds;
            dstr_init(&ds);
            dstr_add_char(&ds, c);

            while ((c = getchar()) && (isalnum(c) || c == '_')) {
                dstr_add_char(&ds, c);
            }

            ungetc(c, stdin);

            // klicova slova
            if (strcmp(ds.str, "def") == 0)
                token.type = TOKEN_KW_DEF;
            else if (strcmp(ds.str, "val") == 0)
                token.type = TOKEN_KW_VAL;
            else if (strcmp(ds.str, "var") == 0)
                token.type = TOKEN_KW_VAR;
            else if (strcmp(ds.str, "if") == 0)
                token.type = TOKEN_KW_IF;
            else if (strcmp(ds.str, "then") == 0)
                token.type = TOKEN_KW_THEN;
            else if (strcmp(ds.str, "else") == 0)
                token.type = TOKEN_KW_ELSE;
            else if (strcmp(ds.str, "while") == 0)
                token.type = TOKEN_KW_WHILE;
            else if (strcmp(ds.str, "do") == 0)
                token.type = TOKEN_KW_DO;
            else if (strcmp(ds.str, "return") == 0)
                token.type = TOKEN_KW_RETURN;
            else if (strcmp(ds.str, "import") == 0)
                token.type = TOKEN_KW_IMPORT;
            // datove typy
            else if (strcmp(ds.str, "Int") == 0)
                token.type = TOKEN_KW_INT;
            else if (strcmp(ds.str, "Double") == 0)
                token.type = TOKEN_KW_DOUBLE;
            else if (strcmp(ds.str, "String") == 0)
                token.type = TOKEN_KW_STRING;
            else if (strcmp(ds.str, "Unit") == 0)
                token.type = TOKEN_KW_UNIT;
            else if (strcmp(ds.str, "Boolean") == 0)
                token.type = TOKEN_KW_BOOLEAN;
            else {
                token.type = TOKEN_IDENTIFIER;
                token.attr.str_val = ds.str;
                return token;
            }

            dstr_free(&ds);
            return token;
        }

        lex_error("Neznamy znak na vstupu");
    }
}