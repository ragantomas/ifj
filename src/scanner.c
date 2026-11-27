/**
 * @file scanner.c
 * @brief Lexikální analyzátor pro jazyk IFJ26
 *
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Autori:
 *   - xnaumem00 (Mariia Naumenko)
 */

// Knihovny
#include "scanner.h"
#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static FILE *source = NULL;
static int current_line = 1;

// Zanoreni zavorek - uvnitr zavorek ignorujeme novy radek a odsazeni
static int paren_depth = 0;                    // aktualni hloubka zanoreni
static bool check_continuation_indent = false; // zda mame kontrolovat odsazeni nasl radku
static int continuation_spaces = 0;            // počet mezer na zacatku radku
static bool continuation_has_tab = false;      // je li tabulator
static bool continuation_after_comment = false;

// Zasobnik pro spravu odsazeni (INDENT a DEDENT)
#define MAX_INDENTS 128
static int indents[MAX_INDENTS] = {0};
static int indent_top = 0; // index vrcholu zasobniku
static int dedents_to_emit = 0;
static bool need_indent_check = true;
static bool at_eof = false;

// Dynamicky retezec kam ukladame nactene znaky
typedef struct {
    char *buf;
    size_t len;
    size_t cap;
} StrBuf;

// Funkce pro inicializaci retezce a alokaci pameti
static bool strbuf_init(StrBuf *sb) {
    sb->cap = 32;
    sb->len = 0;
    sb->buf = malloc(sb->cap);
    if (!sb->buf)
        return false;
    sb->buf[0] = '\0';
    return true;
}

// Funkce pro pridani znaku na konec retezce

static bool strbuf_append(StrBuf *sb, char c) {
    if (sb->len + 1 >= sb->cap) {
        size_t new_cap = sb->cap * 2;
        char *tmp = realloc(sb->buf, new_cap);
        if (!tmp)
            return false;
        sb->buf = tmp;
        sb->cap = new_cap;
    }
    sb->buf[sb->len++] = c;
    sb->buf[sb->len] = '\0';
    return true;
}

// Uvolneni pameti retezce
static void strbuf_free(StrBuf *sb) {
    if (sb->buf) {
        free(sb->buf);
        sb->buf = NULL;
    }
    sb->len = 0;
    sb->cap = 0;
}

// Chyby
static void error_lex(const char *msg) {
    fprintf(stderr, "Lexikalni chyba (1) na radku %d: %s\n", current_line, msg);
    exit(1);
}

static void error_internal(const char *msg) {
    fprintf(stderr, "Interni chyba (99): %s\n", msg);
    exit(99);
}

// Cte znak ze vstupu
static int read_char(void) { return fgetc(source ? source : stdin); }

// Vraci znak pokud identifikator skoncil
static void unread_char(int c) {
    if (c != EOF) {
        ungetc(c, source ? source : stdin);
    }
}
// Nastaveni pocatecniho stavu scanneru
void scanner_init(FILE *input) {
    source = input;
    current_line = 1;
    paren_depth = 0;
    check_continuation_indent = false;
    continuation_spaces = 0;
    continuation_has_tab = false;
    continuation_after_comment = false;
    indent_top = 0;
    indents[0] = 0;
    dedents_to_emit = 0;
    need_indent_check = true;
    at_eof = false;
}

// Uvolneni alokovane pameti tokenu
void token_free(Token *token) {
    if (!token)
        return;
    if ((token->type == TOKEN_IDENTIFIER || token->type == TOKEN_STRING_LITERAL) &&
        token->attr.str_val) {
        free(token->attr.str_val);
        token->attr.str_val = NULL;
    }
}

// Vyhledani klicovych slov
static TokenType get_keyword_type(const char *s) {
    if (!strcmp(s, "def"))
        return TOKEN_KW_DEF;
    if (!strcmp(s, "do"))
        return TOKEN_KW_DO;
    if (!strcmp(s, "Double"))
        return TOKEN_KW_DOUBLE;
    if (!strcmp(s, "else"))
        return TOKEN_KW_ELSE;
    if (!strcmp(s, "if"))
        return TOKEN_KW_IF;
    if (!strcmp(s, "import"))
        return TOKEN_KW_IMPORT;
    if (!strcmp(s, "Int"))
        return TOKEN_KW_INT;
    if (!strcmp(s, "return"))
        return TOKEN_KW_RETURN;
    if (!strcmp(s, "String"))
        return TOKEN_KW_STRING;
    if (!strcmp(s, "then"))
        return TOKEN_KW_THEN;
    if (!strcmp(s, "Unit"))
        return TOKEN_KW_UNIT;
    if (!strcmp(s, "val"))
        return TOKEN_KW_VAL;
    if (!strcmp(s, "var"))
        return TOKEN_KW_VAR;
    if (!strcmp(s, "while"))
        return TOKEN_KW_WHILE;

    // Rozsireni
    if (!strcmp(s, "Boolean"))
        return TOKEN_KW_BOOLEAN;
    if (!strcmp(s, "case"))
        return TOKEN_KW_CASE;
    if (!strcmp(s, "class"))
        return TOKEN_KW_CLASS;
    if (!strcmp(s, "extension"))
        return TOKEN_KW_EXTENSION;
    if (!strcmp(s, "for"))
        return TOKEN_KW_FOR;
    if (!strcmp(s, "List"))
        return TOKEN_KW_LIST;
    if (!strcmp(s, "match"))
        return TOKEN_KW_MATCH;
    if (!strcmp(s, "type"))
        return TOKEN_KW_TYPE;
    if (!strcmp(s, "to"))
        return TOKEN_KW_TO;
    if (!strcmp(s, "until"))
        return TOKEN_KW_UNTIL;
    if (!strcmp(s, "by"))
        return TOKEN_KW_BY;
    if (!strcmp(s, "true"))
        return TOKEN_KW_TRUE;
    if (!strcmp(s, "false"))
        return TOKEN_KW_FALSE;

    return TOKEN_IDENTIFIER;
}

// Zpracovani mezer na zacatku radku a generovani INDENT/DEDENT
// Ignoruje prazdne a radky pouze s komentari
static bool handle_indentation(Token *tok) {
    int spaces = 0;
    bool after_comment = false;
    bool has_tab = false;
    while (1) {
        int c;

        while ((c = read_char()) != EOF) {
            if (c == ' ') {
                if (!after_comment)
                    spaces++;
            } else if (c == '\t') {
                if (!after_comment)
                    has_tab = true;
            } else {
                break;
            }
        }

        // Na zacatku radku konec souboru
        if (c == EOF) {
            if (indent_top > 0) {
                indent_top--;
                tok->type = TOKEN_DEDENT;
                tok->line = current_line;
                return true;
            }
            tok->type = TOKEN_EOF;
            tok->line = current_line;
            at_eof = true;
            return true;
        }

        // Prazdny radek s novym radkem
        if (c == '\r') {
            int c2 = read_char();
            if (c2 == '\n')
                c = '\n';
            else
                unread_char(c2);
        }

        if (c == '\n') {
            current_line++;
            spaces = 0;
            after_comment = false;
            has_tab = false;
            continue; // prazdne radky nemeni uroven odsazeni
        }

        // Radky obsahujici pouze komentar
        if (c == '/') {
            int c2 = read_char();
            if (c2 == '/') {
                // Radkovy komentar (preskocit radek)
                while ((c = read_char()) != EOF && c != '\n')
                    ;
                if (c == '\n') {
                    current_line++;
                    spaces = 0;
                    after_comment = false;
                    has_tab = false;
                }
                continue;
            } else if (c2 == '*') {
                // Blokovy komentar
                int depth = 1;
                bool had_nl = false;

                while (depth > 0) {
                    int b = read_char();
                    if (b == EOF)
                        error_lex("Neukonceny blokovy komentar");
                    if (b == '\n') {
                        current_line++;
                        had_nl = true;
                    } else if (b == '/') {
                        int b2 = read_char();
                        if (b2 == '*')
                            depth++;
                        else
                            unread_char(b2);
                    } else if (b == '*') {
                        int b2 = read_char();
                        if (b2 == '/')
                            depth--;
                        else
                            unread_char(b2);
                    }
                }
                if (had_nl) {
                    while ((c = read_char()) != EOF && c != '\n') {
                        if (c != ' ' && c != '\t' && c != '\r') {
                            error_lex("Viceradkovy komentar - za nim nesmi byt dalsi tokeny");
                        }
                    }
                    unread_char(c);
                    spaces = 0;
                }
                after_comment = true;
                continue;
            } else {
                unread_char(c2);
            }
        }

        // Prvni platny znak
        if (has_tab) {
            error_lex("Tabulator na zacatku radku neni povolen");
        }
        unread_char(c);
        need_indent_check = false;

        int cur = indents[indent_top];

        if (spaces > cur) {
            if (indent_top + 1 >= MAX_INDENTS) {
                error_internal("Prekrocena maximalni hloubka zanoreni odsazeni");
            }
            indents[++indent_top] = spaces;
            tok->type = TOKEN_INDENT;
            tok->line = current_line;
            return true;
        }

        if (spaces < cur) {
            while (indent_top > 0 && indents[indent_top] > spaces) {
                indent_top--;
                dedents_to_emit++;
            }

            if (indents[indent_top] != spaces) {
                error_lex("Nespravna uroven odskoku (DEDENT nesouhlasi s predchozi urovni)");
            }

            dedents_to_emit--;
            tok->type = TOKEN_DEDENT;
            tok->line = current_line;
            return true;
        }

        // Stejne odsazeni jako minule
        return false;
    }
}
static void check_continuation(void) {
    if (!check_continuation_indent)
        return;

    if (continuation_has_tab) {
        error_lex("Tabulator na zacatku radku neni povolen");
    }

    if (continuation_spaces <= indents[indent_top]) {
        error_lex("Nedostatecne odsazeni uvnitr zavorek");
    }

    check_continuation_indent = false;
}
Token get_next_token(void) {
    Token tok;
    tok.attr.str_val = NULL;
    tok.line = current_line;

    // Pokud z minuleho radku zbyly DEDENTy, postupne je vratime
    if (dedents_to_emit > 0) {
        dedents_to_emit--;
        tok.type = TOKEN_DEDENT;
        tok.line = current_line;
        return tok;
    }

    // Doreseni zbylych DEDENTu na konci souboru
    if (at_eof) {
        if (indent_top > 0) {
            indent_top--;
            tok.type = TOKEN_DEDENT;
            tok.line = current_line;
            return tok;
        }
        tok.type = TOKEN_EOF;
        tok.line = current_line;
        return tok;
    }

    while (1) {
        // Kontrola odsazeni na zacatku radku (jen mimo zavorky!)
        if (need_indent_check && paren_depth == 0) {
            if (handle_indentation(&tok)) {
                return tok;
            }
        }

        int c = read_char();

        // Mezery a tabulatory uvnitr radku ignorujeme
        if (c == ' ' || c == '\t' || c == '\r') {
            if (check_continuation_indent && !continuation_after_comment) {
                if (c == ' ')
                    continuation_spaces++;
                else if (c == '\t')
                    continuation_has_tab = true;
            }
            continue;
        }

        // Konec radku
        if (c == '\n') {
            current_line++;
            // Uvnitr zavorek je LF jen bily znak, nerozdeluje prikazy
            if (paren_depth > 0) {
                check_continuation_indent = true;
                continuation_spaces = 0;
                continuation_has_tab = false;
                continuation_after_comment = false;
                continue;
            }
            need_indent_check = true;
            tok.type = TOKEN_NEWLINE;
            tok.line = current_line - 1;
            return tok;
        }

        if (c == EOF) {
            at_eof = true;
            if (indent_top > 0) {
                indent_top--;
                tok.type = TOKEN_DEDENT;
                tok.line = current_line;
                return tok;
            }
            tok.type = TOKEN_EOF;
            tok.line = current_line;
            return tok;
        }

        // Komentare
        if (c == '/') {
            int next = read_char();
            if (next == '/') {
                // Radkovy komentar
                while ((c = read_char()) != EOF && c != '\n')
                    ;
                if (c == '\n') {
                    current_line++;
                    if (paren_depth == 0) {
                        need_indent_check = true;
                        tok.type = TOKEN_NEWLINE;
                        tok.line = current_line - 1;
                        return tok;
                    } else {
                        check_continuation_indent = true;
                        continuation_spaces = 0;
                        continuation_has_tab = false;
                        continuation_after_comment = false;
                    }
                }
                continue;
            } else if (next == '*') {
                // Blokovy komentar s vnorenim
                if (check_continuation_indent) {
                    continuation_after_comment = true;
                }

                int depth = 1;
                bool had_nl = false;
                while (depth > 0) {
                    c = read_char();
                    if (c == EOF)
                        error_lex("Neukonceny blokovy komentar");
                    if (c == '\n') {
                        current_line++;
                        had_nl = true;
                    } else if (c == '/') {
                        int c2 = read_char();
                        if (c2 == '*')
                            depth++;
                        else
                            unread_char(c2);
                    } else if (c == '*') {
                        int c2 = read_char();
                        if (c2 == '/')
                            depth--;
                        else
                            unread_char(c2);
                    }
                }

                // Pokud viceradkovy komentar skoncil, musi nasledovat konec radku
                if (had_nl) {
                    while ((c = read_char()) != EOF && c != '\n') {
                        if (c != ' ' && c != '\t' && c != '\r') {
                            error_lex("Za viceradkovym blokovym komentarem nesmi byt na stejnem "
                                      "radku dalsi tokeny");
                        }
                    }

                    if (c == '\n')
                        current_line++;

                    if (paren_depth == 0) {
                        need_indent_check = true;
                        tok.type = TOKEN_NEWLINE;
                        tok.line = current_line - 1;
                        return tok;
                    } else if (c == '\n') {
                        check_continuation_indent = true;
                        continuation_spaces = 0;
                        continuation_has_tab = false;
                        continuation_after_comment = false;
                    }
                }
                continue;
            } else {
                check_continuation();
                unread_char(next);
                tok.type = TOKEN_DIV;
                tok.line = current_line;
                return tok;
            }
        }
        check_continuation();
        // Retezcove literaly
        if (c == '"') {
            StrBuf sb;
            if (!strbuf_init(&sb))
                error_internal("Chyba alokace");

            int p1 = read_char();
            int p2 = read_char();

            if (p1 == '"' && p2 == '"') {
                // Viceradkovy retezec """..."""
                while (1) {
                    c = read_char();
                    if (c == EOF) {
                        strbuf_free(&sb);
                        error_lex("Neukonceny viceradkovy retezec (ocekavano \"\"\")");
                    }
                    if (c == '\n')
                        current_line++;
                    if (c == '"') {
                        int q2 = read_char();
                        int q3 = read_char();
                        if (q2 == '"' && q3 == '"')
                            break;
                        unread_char(q3);
                        unread_char(q2);
                    }
                    strbuf_append(&sb, (char)c);
                }
            } else {
                // Bezny jednoradkovy retezec "..."
                unread_char(p2);
                unread_char(p1);

                while ((c = read_char()) != EOF && c != '"' && c != '\n') {
                    if (c == '\\') {
                        int esc = read_char();
                        if (esc == 'n')
                            strbuf_append(&sb, '\n');
                        else if (esc == 'r')
                            strbuf_append(&sb, '\r');
                        else if (esc == 't')
                            strbuf_append(&sb, '\t');
                        else if (esc == '"')
                            strbuf_append(&sb, '"');
                        else if (esc == '\\')
                            strbuf_append(&sb, '\\');
                        else {
                            strbuf_free(&sb);
                            error_lex("Neplatna escape sekvence v retezci");
                        }
                    } else {
                        strbuf_append(&sb, (char)c);
                    }
                }

                if (c != '"') {
                    strbuf_free(&sb);
                    error_lex("Neukonceny retezec na radku");
                }
            }

            tok.type = TOKEN_STRING_LITERAL;
            tok.attr.str_val = sb.buf;
            tok.line = current_line;
            return tok;
        }

        // Ciselne literaly (Int a Double) vcetne tvaru .5 a exponentu
        if (isdigit(c) || c == '.') {
            if (c == '.') {
                int peek = read_char();
                if (!isdigit(peek)) {
                    unread_char(peek);
                    tok.type = TOKEN_DOT;
                    tok.line = current_line;
                    return tok;
                }
                unread_char(peek);
            }

            StrBuf sb;
            if (!strbuf_init(&sb))
                error_internal("Chyba alokace");

            bool is_double = (c == '.');
            bool has_exp = false;
            char prev = (char)c;
            bool starts_with_zero = (c == '0');

            strbuf_append(&sb, (char)c);

            // Cela cast
            if (c != '.') {
                while ((c = read_char()) != EOF) {
                    if (isdigit(c)) {
                        strbuf_append(&sb, (char)c);
                        prev = (char)c;
                    } else if (c == '_') {
                        if (prev == '_') {
                            strbuf_free(&sb);
                            error_lex("Podtrzitko v cisle smi byt jen mezi dvema cislicemi");
                        }
                        prev = '_';
                    } else {
                        break;
                    }
                }
                if (prev == '_') {
                    strbuf_free(&sb);
                    error_lex("Podtrzitko nesmi byt na konci cele casti cisla");
                }
            }

            // Desetinna cast
            if (c == '.') {
                is_double = true;
                if (sb.len == 0 || sb.buf[sb.len - 1] != '.') {
                    strbuf_append(&sb, '.');
                }
                prev = '.';
                int next_d = read_char();
                if (!isdigit(next_d)) {
                    strbuf_free(&sb);
                    error_lex("Za desetinnou teckou musi byt cislice");
                }
                strbuf_append(&sb, (char)next_d);
                prev = (char)next_d;

                while ((c = read_char()) != EOF) {
                    if (isdigit(c)) {
                        strbuf_append(&sb, (char)c);
                        prev = (char)c;
                    } else if (c == '_') {
                        if (prev == '_') {
                            strbuf_free(&sb);
                            error_lex("Podtrzitko v cisle smi byt jen mezi dvema cislicemi");
                        }
                        prev = '_';
                    } else {
                        break;
                    }
                }
                if (prev == '_') {
                    strbuf_free(&sb);
                    error_lex("Podtrzitko nesmi byt na konci desetinne casti");
                }
            }

            // Exponent [eE][+-]?[0-9]+
            if (c == 'e' || c == 'E') {
                is_double = true;
                has_exp = true;
                strbuf_append(&sb, 'e');

                int sgn = read_char();
                if (sgn == '+' || sgn == '-') {
                    strbuf_append(&sb, (char)sgn);
                    prev = (char)sgn;
                    c = read_char();
                } else {
                    c = sgn;
                    prev = 'e';
                }

                if (!isdigit(c)) {
                    strbuf_free(&sb);
                    error_lex("V exponentu musi nasledovat cislice");
                }
                strbuf_append(&sb, (char)c);
                prev = (char)c;

                while ((c = read_char()) != EOF) {
                    if (isdigit(c)) {
                        strbuf_append(&sb, (char)c);
                        prev = (char)c;
                    } else if (c == '_') {
                        if (prev == '_') {
                            strbuf_free(&sb);
                            error_lex("Podtrzitko v exponentu smi byt jen mezi cislicemi");
                        }
                        prev = '_';
                    } else {
                        break;
                    }
                }
                if (prev == '_') {
                    strbuf_free(&sb);
                    error_lex("Podtrzitko nesmi byt na konci exponentu");
                }
            }

            // 'd' nebo 'D'
            if (is_double && (c == 'd' || c == 'D')) {
                c = read_char();
            }

            // Znak za ciselnym literalem
            if (isalnum(c) || c == '_') {
                strbuf_free(&sb);
                error_lex("Neplatny znak za ciselnym literalem");
            }

            unread_char(c);

            tok.line = current_line;
            if (is_double || has_exp) {
                tok.type = TOKEN_DOUBLE_LITERAL;
                tok.attr.double_val = strtod(sb.buf, NULL);
            } else {
                tok.type = TOKEN_INT_LITERAL;
                if (starts_with_zero && sb.len > 1) {
                    strbuf_free(&sb);
                    error_lex("Nenulovy int nesmi zacinat nulou");
                }
                tok.attr.int_val = strtoll(sb.buf, NULL, 10);
            }

            strbuf_free(&sb);
            return tok;
        }

        // Identifikatory, klicova slova a samotne podtrzitko
        if (isalpha(c) || c == '_') {
            StrBuf sb;
            if (!strbuf_init(&sb))
                error_internal("Chyba alokace");
            strbuf_append(&sb, (char)c);

            int first = c;
            while ((c = read_char()) != EOF && (isalnum(c) || c == '_')) {
                strbuf_append(&sb, (char)c);
            }
            unread_char(c);

            tok.line = current_line;

            // Samotne podtrzitko neni identifikator (pro vzory case _ =>)
            if (first == '_' && sb.len == 1) {
                strbuf_free(&sb);
                tok.type = TOKEN_UNDERSCORE;
                return tok;
            }

            TokenType kw = get_keyword_type(sb.buf);
            if (kw != TOKEN_IDENTIFIER) {
                strbuf_free(&sb);
                tok.type = kw;
                return tok;
            }

            tok.type = TOKEN_IDENTIFIER;
            tok.attr.str_val = sb.buf;
            return tok;
        }

        // Operatory a interpunkce
        tok.line = current_line;

        switch (c) {
        case '+': {
            int next = read_char();
            if (next == '+') {
                tok.type = TOKEN_PLUS_PLUS;
                return tok;
            }
            unread_char(next);
            tok.type = TOKEN_PLUS;
            return tok;
        }
        case '-':
            tok.type = TOKEN_MINUS;
            return tok;
        case '*':
            tok.type = TOKEN_MUL;
            return tok;
        case '=': {
            int next = read_char();
            if (next == '=') {
                tok.type = TOKEN_EQ;
                return tok;
            }
            if (next == '>') {
                tok.type = TOKEN_ARROW;
                return tok;
            }
            unread_char(next);
            tok.type = TOKEN_ASSIGN;
            return tok;
        }
        case '!': {
            int next = read_char();
            if (next == '=') {
                tok.type = TOKEN_NEQ;
                return tok;
            }
            unread_char(next);
            tok.type = TOKEN_NOT;
            return tok;
        }
        case '<': {
            int next = read_char();
            if (next == '=') {
                tok.type = TOKEN_LTE;
                return tok;
            }
            if (next == '-') {
                tok.type = TOKEN_LEFT_ARROW;
                return tok;
            }
            unread_char(next);
            tok.type = TOKEN_LT;
            return tok;
        }
        case '>': {
            int next = read_char();
            if (next == '=') {
                tok.type = TOKEN_GTE;
                return tok;
            }
            unread_char(next);
            tok.type = TOKEN_GT;
            return tok;
        }
        case '&': {
            int next = read_char();
            if (next == '&') {
                tok.type = TOKEN_AND;
                return tok;
            }
            unread_char(next);
            error_lex("Neplatny znak '&' (ocekavano '&&')");
            break;
        }
        case '|': {
            int next = read_char();
            if (next == '|') {
                tok.type = TOKEN_OR;
                return tok;
            }
            unread_char(next);
            tok.type = TOKEN_PIPE;
            return tok;
        }
        case '(':
            paren_depth++;
            tok.type = TOKEN_LPAREN;
            return tok;
        case ')':
            if (paren_depth > 0)
                paren_depth--;
            tok.type = TOKEN_RPAREN;
            return tok;
        case '[':
            paren_depth++;
            tok.type = TOKEN_LBRACKET;
            return tok;
        case ']':
            if (paren_depth > 0)
                paren_depth--;
            tok.type = TOKEN_RBRACKET;
            return tok;
        case ':':
            tok.type = TOKEN_COLON;
            return tok;
        case ',':
            tok.type = TOKEN_COMMA;
            return tok;
        case ';':
            tok.type = TOKEN_SEMICOLON;
            return tok;
        case '@': {
            int next = read_char();

            if (next != 'm') {
                error_lex("Neplatny zapis anotace @main");
            }

            unread_char(next);
            tok.type = TOKEN_AT;
            return tok;
        }
        default: {
            char err[64];
            snprintf(err, sizeof(err), "Nepovoleny znak na vstupu: '%c' (ASCII %d)", c, c);
            error_lex(err);
        }
        }
    }
}
// Prevod typu tokenu na text pro vypis
const char *token_type_to_string(TokenType type) {
    switch (type) {
    case TOKEN_EOF:
        return "TOKEN_EOF";
    case TOKEN_IDENTIFIER:
        return "TOKEN_IDENTIFIER";
    case TOKEN_INT_LITERAL:
        return "TOKEN_INT_LITERAL";
    case TOKEN_DOUBLE_LITERAL:
        return "TOKEN_DOUBLE_LITERAL";
    case TOKEN_STRING_LITERAL:
        return "TOKEN_STRING_LITERAL";
    case TOKEN_KW_DEF:
        return "TOKEN_KW_DEF";
    case TOKEN_KW_DO:
        return "TOKEN_KW_DO";
    case TOKEN_KW_DOUBLE:
        return "TOKEN_KW_DOUBLE";
    case TOKEN_KW_ELSE:
        return "TOKEN_KW_ELSE";
    case TOKEN_KW_IF:
        return "TOKEN_KW_IF";
    case TOKEN_KW_IMPORT:
        return "TOKEN_KW_IMPORT";
    case TOKEN_KW_INT:
        return "TOKEN_KW_INT";
    case TOKEN_KW_RETURN:
        return "TOKEN_KW_RETURN";
    case TOKEN_KW_STRING:
        return "TOKEN_KW_STRING";
    case TOKEN_KW_THEN:
        return "TOKEN_KW_THEN";
    case TOKEN_KW_UNIT:
        return "TOKEN_KW_UNIT";
    case TOKEN_KW_VAL:
        return "TOKEN_KW_VAL";
    case TOKEN_KW_VAR:
        return "TOKEN_KW_VAR";
    case TOKEN_KW_WHILE:
        return "TOKEN_KW_WHILE";
    case TOKEN_KW_BOOLEAN:
        return "TOKEN_KW_BOOLEAN";
    case TOKEN_KW_CASE:
        return "TOKEN_KW_CASE";
    case TOKEN_KW_CLASS:
        return "TOKEN_KW_CLASS";
    case TOKEN_KW_EXTENSION:
        return "TOKEN_KW_EXTENSION";
    case TOKEN_KW_FOR:
        return "TOKEN_KW_FOR";
    case TOKEN_KW_LIST:
        return "TOKEN_KW_LIST";
    case TOKEN_KW_MATCH:
        return "TOKEN_KW_MATCH";
    case TOKEN_KW_TYPE:
        return "TOKEN_KW_TYPE";
    case TOKEN_KW_TO:
        return "TOKEN_KW_TO";
    case TOKEN_KW_UNTIL:
        return "TOKEN_KW_UNTIL";
    case TOKEN_KW_BY:
        return "TOKEN_KW_BY";
    case TOKEN_KW_TRUE:
        return "TOKEN_KW_TRUE";
    case TOKEN_KW_FALSE:
        return "TOKEN_KW_FALSE";
    case TOKEN_PLUS:
        return "TOKEN_PLUS";
    case TOKEN_MINUS:
        return "TOKEN_MINUS";
    case TOKEN_MUL:
        return "TOKEN_MUL";
    case TOKEN_DIV:
        return "TOKEN_DIV";
    case TOKEN_ASSIGN:
        return "TOKEN_ASSIGN";
    case TOKEN_EQ:
        return "TOKEN_EQ";
    case TOKEN_NEQ:
        return "TOKEN_NEQ";
    case TOKEN_LT:
        return "TOKEN_LT";
    case TOKEN_LTE:
        return "TOKEN_LTE";
    case TOKEN_GT:
        return "TOKEN_GT";
    case TOKEN_GTE:
        return "TOKEN_GTE";
    case TOKEN_NOT:
        return "TOKEN_NOT";
    case TOKEN_AND:
        return "TOKEN_AND";
    case TOKEN_OR:
        return "TOKEN_OR";
    case TOKEN_ARROW:
        return "TOKEN_ARROW";
    case TOKEN_LEFT_ARROW:
        return "TOKEN_LEFT_ARROW";
    case TOKEN_PIPE:
        return "TOKEN_PIPE";
    case TOKEN_PLUS_PLUS:
        return "TOKEN_PLUS_PLUS";
    case TOKEN_LPAREN:
        return "TOKEN_LPAREN";
    case TOKEN_RPAREN:
        return "TOKEN_RPAREN";
    case TOKEN_LBRACKET:
        return "TOKEN_LBRACKET";
    case TOKEN_RBRACKET:
        return "TOKEN_RBRACKET";
    case TOKEN_COLON:
        return "TOKEN_COLON";
    case TOKEN_COMMA:
        return "TOKEN_COMMA";
    case TOKEN_SEMICOLON:
        return "TOKEN_SEMICOLON";
    case TOKEN_DOT:
        return "TOKEN_DOT";
    case TOKEN_AT:
        return "TOKEN_AT";
    case TOKEN_UNDERSCORE:
        return "TOKEN_UNDERSCORE";
    case TOKEN_NEWLINE:
        return "TOKEN_NEWLINE";
    case TOKEN_INDENT:
        return "TOKEN_INDENT";
    case TOKEN_DEDENT:
        return "TOKEN_DEDENT";
    case TOKEN_ERROR:
        return "TOKEN_ERROR";
    default:
        return "TOKEN_UNKNOWN";
    }
}
