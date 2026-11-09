// Projekt: prekladac IFJ26
// Subor: scanner.c
// Autor: Daniel Strempek (xstremd00)

#include "scanner.h"
#include "dstring.h"

#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// cislo aktualneho riadku vstupu
static int line = 1;

// zisti ci je slovo klucove slovo a vrati jeho typ tokenu
// ak to nie je klucove slovo vrati TOKEN_IDENTIFIER
static TokenType keyword_type(const char* word)
{
    if (strcmp(word, "def") == 0) {
        return TOKEN_KW_DEF;
    } else if (strcmp(word, "do") == 0) {
        return TOKEN_KW_DO;
    } else if (strcmp(word, "Double") == 0) {
        return TOKEN_KW_DOUBLE;
    } else if (strcmp(word, "else") == 0) {
        return TOKEN_KW_ELSE;
    } else if (strcmp(word, "if") == 0) {
        return TOKEN_KW_IF;
    } else if (strcmp(word, "import") == 0) {
        return TOKEN_KW_IMPORT;
    } else if (strcmp(word, "Int") == 0) {
        return TOKEN_KW_INT;
    } else if (strcmp(word, "return") == 0) {
        return TOKEN_KW_RETURN;
    } else if (strcmp(word, "String") == 0) {
        return TOKEN_KW_STRING;
    } else if (strcmp(word, "then") == 0) {
        return TOKEN_KW_THEN;
    } else if (strcmp(word, "Unit") == 0) {
        return TOKEN_KW_UNIT;
    } else if (strcmp(word, "val") == 0) {
        return TOKEN_KW_VAL;
    } else if (strcmp(word, "var") == 0) {
        return TOKEN_KW_VAR;
    } else if (strcmp(word, "while") == 0) {
        return TOKEN_KW_WHILE;
    } else {
        return TOKEN_IDENTIFIER;
    }
}

// precita identifikator alebo klucove slovo prvy znak c uz je precitany
// vrati 0 ak je vsetko v poriadku 1 pri lexikalnej chybe 99 pri chybe alokacie pamate
static int read_word(Token* token, int c)
{
    DString s;
    if (!dstring_init(&s)) {
        return 99;
    }

    // citame kym znaky patria do mena
    while (isalpha(c) || isdigit(c) || c == '_') {
        if (!dstring_add_char(&s, c)) {
            dstring_free(&s);
            return 99;
        }
        c = getchar();
    }
    // prvy znak ktory do mena nepatri vratime na vstup
    ungetc(c, stdin);

    // samotne '_' nie je identifikator
    if (strcmp(s.data, "_") == 0) {
        fprintf(stderr, "Lexikalna chyba na riadku %d: samotne '_' nie je identifikator\n", line);
        dstring_free(&s);
        return 1;
    }

    token->type = keyword_type(s.data);

    // identifikator si uchova kopiu textu
    if (token->type == TOKEN_IDENTIFIER) {
        token->text = dstring_copy(&s);
        if (token->text == NULL) {
            dstring_free(&s);
            return 99;
        }
    }

    dstring_free(&s);
    return 0;
}

// stavy automatu pre cisla
typedef enum {
    CELE_CISLO,
    NULA,
    NEPLATNE,
    DOT,
    NEPL_DES,
    DESATINNE,
    PODCIARK_DES,
    NEPL_EXP,
    NEPL_EXP_2,
    EXP,
    PODCIARK_EXP,
    PRIPONA
} NumberState;

// ulozi cele cislo z retazca do tokenu a uvolni retazec
static int finish_int(Token* token, DString* s)
{
    token->type = TOKEN_INT;
    token->int_value = strtoll(s->data, NULL, 10);
    dstring_free(s);
    return 0;
}

// ulozi desatinne cislo z retazca do tokenu a uvolni retazec
static int finish_float(Token* token, DString* s)
{
    token->type = TOKEN_FLOAT;
    token->float_value = strtod(s->data, NULL);
    dstring_free(s);
    return 0;
}

// vypise chybu v zapise cisla a uvolni retazec
static int number_error(DString* s)
{
    fprintf(stderr, "Lexikalna chyba na riadku %d: chybny zapis cisla\n", line);
    dstring_free(s);
    return 1;
}

// precita cele alebo desatinne cislo alebo bodku prvy znak c uz je precitany
// vrati 0 ak je vsetko v poriadku 1 pri lexikalnej chybe 99 pri chybe alokacie pamate
static int read_number(Token* token, int c)
{
    DString s;
    if (!dstring_init(&s)) {
        return 99;
    }

    // pociatocny stav podla prveho znaku
    NumberState state;
    if (c == '0') {
        state = NULA;
    } else if (c == '.') {
        state = DOT;
    } else {
        state = CELE_CISLO;
    }

    while (true) {
        // znak do textu cisla okrem _ a pripony d D
        if (c != '_' && c != 'd' && c != 'D') {
            if (!dstring_add_char(&s, c)) {
                dstring_free(&s);
                return 99;
            }
        }

        c = getchar();

        switch (state) {
        case CELE_CISLO:
            if (isdigit(c)) {
                state = CELE_CISLO;
            } else if (c == '_') {
                state = NEPLATNE;
            } else if (c == '.') {
                state = NEPL_DES;
            } else if (c == 'e' || c == 'E') {
                state = NEPL_EXP;
            } else {
                ungetc(c, stdin);
                return finish_int(token, &s);
            }
            break;

        case NULA:
            if (isdigit(c) || c == '_') {
                // prechod do stavu CHYBA
                return number_error(&s);
            } else if (c == '.') {
                state = NEPL_DES;
            } else if (c == 'e' || c == 'E') {
                state = NEPL_EXP;
            } else {
                ungetc(c, stdin);
                return finish_int(token, &s);
            }
            break;

        case NEPLATNE:
            if (c == '_') {
                state = NEPLATNE;
            } else if (isdigit(c)) {
                state = CELE_CISLO;
            } else {
                return number_error(&s);
            }
            break;

        case DOT:
            if (isdigit(c)) {
                state = DESATINNE;
            } else {
                // samotna bodka
                ungetc(c, stdin);
                dstring_free(&s);
                token->type = TOKEN_DOT;
                return 0;
            }
            break;

        case NEPL_DES:
            if (isdigit(c)) {
                state = DESATINNE;
            } else {
                return number_error(&s);
            }
            break;

        case DESATINNE:
            if (isdigit(c)) {
                state = DESATINNE;
            } else if (c == '_') {
                state = PODCIARK_DES;
            } else if (c == 'e' || c == 'E') {
                state = NEPL_EXP;
            } else if (c == 'd' || c == 'D') {
                state = PRIPONA;
            } else {
                ungetc(c, stdin);
                return finish_float(token, &s);
            }
            break;

        case PODCIARK_DES:
            if (c == '_') {
                state = PODCIARK_DES;
            } else if (isdigit(c)) {
                state = DESATINNE;
            } else {
                return number_error(&s);
            }
            break;

        case NEPL_EXP:
            if (c == '+' || c == '-') {
                state = NEPL_EXP_2;
            } else if (isdigit(c)) {
                state = EXP;
            } else {
                return number_error(&s);
            }
            break;

        case NEPL_EXP_2:
            if (isdigit(c)) {
                state = EXP;
            } else {
                return number_error(&s);
            }
            break;

        case EXP:
            if (isdigit(c)) {
                state = EXP;
            } else if (c == '_') {
                state = PODCIARK_EXP;
            } else if (c == 'd' || c == 'D') {
                state = PRIPONA;
            } else {
                ungetc(c, stdin);
                return finish_float(token, &s);
            }
            break;

        case PODCIARK_EXP:
            if (c == '_') {
                state = PODCIARK_EXP;
            } else if (isdigit(c)) {
                state = EXP;
            } else {
                return number_error(&s);
            }
            break;

        case PRIPONA:
            // z pripony nevedie ziadna sipka
            ungetc(c, stdin);
            return finish_float(token, &s);
        }
    }
}

// precita zo vstupu dalsi token a ulozi ho do *token
// vrati 0 ak je vsetko v poriadku 1 pri lexikalnej chybe 99 pri chybe alokacie pamate
int get_token(Token* token)
{
    // vynulujeme token
    token->text = NULL;
    token->int_value = 0;
    token->float_value = 0.0;

    // medzery medzi tokenmi
    int c = getchar();
    while (c == ' ') {
        c = getchar();
    }

    token->line = line;

    // koniec suboru
    if (c == EOF) {
        token->type = TOKEN_EOF;
        return 0;
    }

    // koniec riadku
    if (c == '\n') {
        token->type = TOKEN_EOL;
        line++;
        return 0;
    }

    // identifikator alebo klucove slovo
    if (isalpha(c) || c == '_') {
        return read_word(token, c);
    }

    // cislo alebo bodka
    if (isdigit(c) || c == '.') {
        return read_number(token, c);
    }

    // < alebo <=
    if (c == '<') {
        c = getchar();
        if (c == '=') {
            token->type = TOKEN_LESS_EQUAL;
        } else {
            ungetc(c, stdin);
            token->type = TOKEN_LESS;
        }
        return 0;
    }

    // > alebo >=
    if (c == '>') {
        c = getchar();
        if (c == '=') {
            token->type = TOKEN_GREATER_EQUAL;
        } else {
            ungetc(c, stdin);
            token->type = TOKEN_GREATER;
        }
        return 0;
    }

    // = alebo ==
    if (c == '=') {
        c = getchar();
        if (c == '=') {
            token->type = TOKEN_EQUAL;
        } else {
            ungetc(c, stdin);
            token->type = TOKEN_ASSIGN;
        }
        return 0;
    }

    // !=
    if (c == '!') {
        c = getchar();
        if (c == '=') {
            token->type = TOKEN_NOT_EQUAL;
        } else {
            fprintf(stderr, "Lexikalna chyba na riadku %d: za '!' musi nasledovat '='\n", line);
            return 1;
        }
        return 0;
    }

    // jednoznakove tokeny
    if (c == '+') {
        token->type = TOKEN_PLUS;
    } else if (c == '-') {
        token->type = TOKEN_MINUS;
    } else if (c == '*') {
        token->type = TOKEN_MUL;
    } else if (c == '/') {
        token->type = TOKEN_DIV;
    } else if (c == '(') {
        token->type = TOKEN_LPAREN;
    } else if (c == ')') {
        token->type = TOKEN_RPAREN;
    } else if (c == ',') {
        token->type = TOKEN_COMMA;
    } else if (c == ':') {
        token->type = TOKEN_COLON;
    } else if (c == ';') {
        token->type = TOKEN_SEMICOLON;
    } else {
        fprintf(stderr, "Lexikalna chyba na riadku %d: neznamy znak '%c'\n", line, c);
        return 1;
    }
    return 0;
}