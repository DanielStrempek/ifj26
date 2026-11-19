// Projekt: prekladac IFJ26
// Subor: hashtable.h
// Autor: Michal Širilla (xsirilm00)

#ifndef HASHTABLE_H
#define HASHTABLE_H

#include <stdbool.h>
#include <stddef.h>

// vnutro tabulky je v hashtable.c
typedef struct HashTable HashTable;

// vytvori prazdnu tabulku, pri chybe alokacii vrati NULL
HashTable* ht_create(void);

// uvolni tabulku, hodnoty na ktore ukazuje neuvolnuje
void ht_free(HashTable* table);

// vlozi dvojicu kluc a hodnota
bool ht_insert(HashTable* table, const char* key, void* value);

// vrati hodnotu ulozenu pod klucom alebo NULL ak tam kluc nie je
void* ht_find(const HashTable* table, const char* key);

// vrati pocet ulozenych dvojic
size_t ht_count(const HashTable* table);

#endif
