// Projekt: prekladac IFJ26
// Subor: scanner.c
// Autor: Daniel Strempek (xstremd00)

#include "scanner.h"
#include "dstring.h"

#include <ctype.h>
#include <stdio.h>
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
    } else if (c == '.') {
        token->type = TOKEN_DOT;
    } else {
        fprintf(stderr, "Lexikalna chyba na riadku %d: neznamy znak '%c'\n", line, c);
        return 1;
    }
    return 0;
}