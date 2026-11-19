// Projekt: prekladac IFJ26
// Subor: hashtable.c
// Autor: Michal Širilla (xsirilm00)

#include "hashtable.h"
#include <stdlib.h>
#include <string.h>

typedef struct {
    void* value;
    char* key;
} HTSlot;

struct HashTable{
    size_t pair_count;
    size_t capacity;
    HTSlot* slot;
};

//djb2 hashovacia funkcia
static size_t ht_func(const char* key) {
    unsigned long hash = 5381;
    int c;

    while ((c = *key++)) {
        hash = ((hash << 5) + hash) + c; 
    }

    return hash;
}

// hladanie policka pre kluc
static HTSlot* ht_find_slot(HTSlot* slots, const char* key, size_t capacity)
{   
    size_t index = ht_func(key) % capacity;

    while(slots[index].key != NULL)
    {
        if (strcmp(slots[index].key, key) == 0) return &slots[index];
        index = (index + 1) % capacity;
    }
    return &slots[index];
}

// zvacsenie tabulky, bool pre check uspesnosti pri volani funkcie
static bool ht_enlarge(HashTable* table, size_t newcapacity)
{
    HTSlot* newslots = calloc(newcapacity, sizeof(HTSlot));
    if(newslots == NULL) return false;

    for(size_t i = 0; i < table->capacity; i++)
    {
        if(table->slot[i].key != NULL)
        {
            HTSlot* newdest = ht_find_slot(newslots, table->slot[i].key, newcapacity);
            newdest->key = table->slot[i].key;
            newdest->value = table->slot[i].value;
        }
    }

    free(table->slot);
    table->slot = newslots;
    table->capacity = newcapacity;
    return true;
}

// vytvori prazdnu tabulku, pri chybe alokacie vrati NULL
HashTable* ht_create(void)
{
    HashTable* table = malloc(sizeof(HashTable));
    if (table == NULL) return NULL;

    table->capacity = 16;
    table->pair_count = 0;
    table->slot = calloc(table->capacity, sizeof(HTSlot));
    if (table->slot == NULL)
        {
            free(table);
            return NULL;
        }

    return table;
}

// uvolni tabulku, hodnoty na ktore ukazuje neuvolnuje, to uvolnuje inde
void ht_free(HashTable* table)
{
     if(table == NULL)
        return;

    for(size_t i = 0; i < table->capacity; i++)
    {
        if(table->slot[i].key != 0)
        free(table->slot[i].key);
    }
    free(table->slot);
    free(table);
}

// vlozi dvojicu kluc a hodnota, pri chybe alokacie vrati false
bool ht_insert(HashTable* table, const char* key, void* value)
{
    if(table == NULL || key == NULL) return false;

    if(table->pair_count +1 > table->capacity *0.7)
        if (ht_enlarge(table, table->capacity *2) == 0)
        return false;

    HTSlot* target_slot = ht_find_slot(table->slot, key, table->capacity);

    if(target_slot->key != NULL && strcmp(target_slot->key, key) == 0)
    {
        target_slot->value = value;
        return true;
    }

    target_slot->key = malloc(strlen(key) + 1); // + prazdny byte
    if(target_slot->key == NULL) return false;
    strcpy(target_slot->key, key);
    target_slot->value = value;
    table->pair_count++;

    return true;
}

// vrati hodnotu ulozenu pod klucom alebo NULL ak tam kluc nie je
void* ht_find(const HashTable* table, const char* key)
{
    if(table == NULL || key == NULL) return NULL;

    HTSlot* target_slot = ht_find_slot(table->slot, key, table->capacity);

    if(target_slot->key != NULL && strcmp(target_slot->key, key) == 0) return target_slot->value;
    return NULL;
}

// vrati pocet ulozenych dvojic
size_t ht_count(const HashTable* table)
{
    if(table == NULL)
        return 0;
    return table->pair_count;
}
