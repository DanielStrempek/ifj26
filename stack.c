// Projekt: prekladac IFJ26
// Subor: stack.c
// Autor: Daniel Strempek (xstremd00)

#include "stack.h"

#include <stdlib.h>

#define STACK_INIT_CAPACITY 8

// pripravi prazdny zasobnik vrati false pri chybe alokacie
bool stack_init(IntStack* s)
{
    s->data = malloc(STACK_INIT_CAPACITY * sizeof(int));
    if (s->data == NULL) {
        s->size = 0;
        s->capacity = 0;
        return false;
    }
    s->size = 0;
    s->capacity = STACK_INIT_CAPACITY;
    return true;
}

// vlozi cislo na vrch zasobnika vrati false pri chybe alokacie
bool stack_push(IntStack* s, int value)
{
    // plny zasobnik zvacsime na dvojnasobok
    if (s->size == s->capacity) {
        size_t new_capacity = s->capacity * 2;
        int* new_data = realloc(s->data, new_capacity * sizeof(int));
        if (new_data == NULL) {
            return false;
        }
        s->data = new_data;
        s->capacity = new_capacity;
    }
    s->data[s->size] = value;
    s->size++;
    return true;
}

// odoberie cislo z vrchu zasobnika
void stack_pop(IntStack* s)
{
    if (s->size > 0) {
        s->size--;
    }
}

// vrati cislo z vrchu zasobnika zasobnik nesmie byt prazdny
int stack_top(const IntStack* s)
{
    return s->data[s->size - 1];
}

// zisti ci je zasobnik prazdny
bool stack_is_empty(const IntStack* s)
{
    return s->size == 0;
}

// uvolni pamat zasobnika
void stack_free(IntStack* s)
{
    free(s->data);
    s->data = NULL;
    s->size = 0;
    s->capacity = 0;
}