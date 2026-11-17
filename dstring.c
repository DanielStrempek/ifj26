// Projekt: prekladac IFJ26
// Subor: dstring.c
// Autor: Daniel Strempek (xstremd00)

#include "dstring.h"

#include <stdlib.h>
#include <string.h>

// pociatocna velkost alokovanej pamate
#define DSTRING_INIT_CAPACITY 8

// inicializuje prazdny retazec s pociatocnou kapacitou,
bool dstring_init(DString* s)
{
    s->data = malloc(DSTRING_INIT_CAPACITY);
    if (s->data == NULL) {
        s->length = 0;
        s->capacity = 0;
        return false;
    }
    s->data[0] = '\0';
    s->length = 0;
    s->capacity = DSTRING_INIT_CAPACITY;
    return true;
}

// prida znak na koniec retazca, ak treba, zdvojnasobi kapacitu,
bool dstring_add_char(DString* s, char c)
{
    // ak nie je miesto pre znak aj pre '\0', zvacsime pamat
    if (s->length + 1 >= s->capacity) {
        size_t new_capacity = s->capacity * 2;
        // najprv do pomocnej premennej, aby sa pri chybe nestratila povodna pamat
        char* new_data = realloc(s->data, new_capacity);
        if (new_data == NULL) {
            return false;
        }
        s->data = new_data;
        s->capacity = new_capacity;
    }
    s->data[s->length] = c;
    s->length++;
    s->data[s->length] = '\0';
    return true;
}

// vymaze obsah retazca, alokovanu pamat ponecha na dalsie pouzitie
void dstring_clear(DString* s)
{
    s->length = 0;
    s->data[0] = '\0';
}

// vytvori novu kopiu textu s presnou velkostou,
char* dstring_copy(const DString* s)
{
    char* copy = malloc(s->length + 1);
    if (copy == NULL) {
        return NULL;
    }
    memcpy(copy, s->data, s->length + 1);
    return copy;
}

// uvolni pamat retazca a vynuluje jeho polozky
void dstring_free(DString* s)
{
    free(s->data);
    s->data = NULL;
    s->length = 0;
    s->capacity = 0;
}