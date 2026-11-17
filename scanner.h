// Projekt: prekladac IFJ26
// Subor: scanner.h
// Autor: Daniel Strempek (xstremd00)

#ifndef SCANNER_H
#define SCANNER_H

// druhy karticiek
typedef enum {
    // mena a hodnoty
    TOKEN_IDENTIFIER,
    TOKEN_INT,
    TOKEN_FLOAT,
    TOKEN_STRING,

    // klucove slova
    TOKEN_KW_DEF,
    TOKEN_KW_DO,
    TOKEN_KW_DOUBLE,
    TOKEN_KW_ELSE,
    TOKEN_KW_IF,
    TOKEN_KW_IMPORT,
    TOKEN_KW_INT,
    TOKEN_KW_RETURN,
    TOKEN_KW_STRING,
    TOKEN_KW_THEN,
    TOKEN_KW_UNIT,
    TOKEN_KW_VAL,
    TOKEN_KW_VAR,
    TOKEN_KW_WHILE,
    TOKEN_KW_BOOLEAN,
    TOKEN_KW_FALSE,
    TOKEN_KW_FOR,
    TOKEN_KW_TRUE,
    TOKEN_AT_MAIN, // @main

    // operatory
    TOKEN_PLUS,
    TOKEN_MINUS,
    TOKEN_MUL,
    TOKEN_DIV,
    TOKEN_EQUAL,
    TOKEN_NOT_EQUAL,
    TOKEN_LESS,
    TOKEN_LESS_EQUAL,
    TOKEN_GREATER,
    TOKEN_GREATER_EQUAL,
    TOKEN_NOT,
    TOKEN_AND,
    TOKEN_OR,

    // stavebne znaky
    TOKEN_ASSIGN,
    TOKEN_LPAREN,
    TOKEN_RPAREN,
    TOKEN_COMMA,
    TOKEN_COLON,
    TOKEN_SEMICOLON,
    TOKEN_DOT,
    TOKEN_ARROW,

    // neviditelne
    TOKEN_EOL, // koniec riadku
    TOKEN_INDENT, // zacina blok (vacsie odsadenie)
    TOKEN_DEDENT, // konci blok (mensie odsadenie)
    TOKEN_EOF, // koniec suboru
} TokenType;

// jedna karticka
typedef struct {
    TokenType type; // druh
    char* text; // text karticky
    long long int_value; // hodnota celeho cisla
    double float_value; // hodnota desatinneho cisla
    int line; // riadok v programe
} Token;

// precita zo vstupu dalsi token a ulozi ho do *token
// vrati 0 ak je vsetko v poriadku 1 pri lexikalnej chybe 99 pri chybe alokacie pamate
int get_token(Token* token);

#endif