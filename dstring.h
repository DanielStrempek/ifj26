// Projekt: prekladac IFJ26
// Subor: dstring.h
// Autor: Daniel Strempek (xstremd00)

#ifndef DSTRING_H
#define DSTRING_H

#include <stdbool.h>
#include <stddef.h>

// dynamicky retazec, pri zaplneni sa automaticky zvacsi
typedef struct {
    char* data; // znaky textu, ukoncene znakom '\0'
    size_t length; // pocet znakov v texte
    size_t capacity; // velkost alokovanej pamate
} DString;

// inicializuje prazdny retazec, pri chybe alokacie vrati false
bool dstring_init(DString* s);

// prida znak na koniec retazca, pri chybe alokacie vrati false
bool dstring_add_char(DString* s, char c);

// vymaze obsah retazca, alokovanu pamat ponecha
void dstring_clear(DString* s);

// vrati novu kopiu textu, pri chybe alokacie vrati NULL
char* dstring_copy(const DString* s);

// uvolni pamat retazca
void dstring_free(DString* s);

#endif