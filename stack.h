// Projekt: prekladac IFJ26
// Subor: stack.h
// Autor: Daniel Strempek (xstremd00)

#ifndef STACK_H
#define STACK_H

#include <stdbool.h>
#include <stddef.h>

// zasobnik celych cisel pri zaplneni sa automaticky zvacsi
typedef struct {
    int* data; // prvky zasobnika data[0] je spodok
    size_t size; // pocet prvkov
    size_t capacity; // pocet prvkov ktore sa zmestia do alokovanej pamate
} IntStack;

// pripravi prazdny zasobnik vrati false pri chybe alokacie
bool stack_init(IntStack* s);

// vlozi cislo na vrch zasobnika vrati false pri chybe alokacie
bool stack_push(IntStack* s, int value);

// odoberie cislo z vrchu zasobnika
void stack_pop(IntStack* s);

// vrati cislo z vrchu zasobnika zasobnik nesmie byt prazdny
int stack_top(const IntStack* s);

// zisti ci je zasobnik prazdny
bool stack_is_empty(const IntStack* s);

// uvolni pamat zasobnika
void stack_free(IntStack* s);

#endif