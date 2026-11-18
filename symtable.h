// Projekt: prekladac IFJ26
// Subor: symtable.h
// Autor: Michal Širilla (xsirilm00)

#ifndef SYMTABLE_H
#define SYMTABLE_H

#include <stdbool.h>

#include "error.h"

// datove typy jazyka IFJ26
typedef enum {
    TYPE_UNKNOWN, 
    TYPE_INT,
    TYPE_DOUBLE,
    TYPE_STRING,
    TYPE_UNIT,
    TYPE_BOOLEAN,
    TYPE_ANY,
} DataType;

// co vieme o jednej premennej alebo parametri
typedef struct VarInfo {
    char* name;
    DataType type;
    bool is_mutable;
    int id; 
    struct VarInfo* next; // interne, zoznam vsetkych premennych pre symtable_free
} VarInfo;

// ako daleko je kontrola tela funkcie (pre odvodenie navratoveho typu)
typedef enum {
    FUNC_NOT_CHECKED, 
    FUNC_IN_PROGRESS, 
    FUNC_CHECKED,
} FuncState;

// co vieme o jednej funkcii (vlastnej aj vstavanej)
typedef struct FuncInfo {
    char* name;
    DataType return_type;
    bool has_explicit_return_type; 
    int param_count;
    char** param_names; 
    DataType* param_types; 
    bool is_main; 
    bool is_builtin; 
    FuncState state; 
    void* node; 
    struct FuncInfo* next;
} FuncInfo;

// tabulka symbolov, vnutro je schovane v symtable.c
typedef struct SymTable SymTable;

// vytvori prazdnu tabulku symbolov, pri chybe alokacie vrati NULL
SymTable* symtable_create(void);

// uvolni tabulku symbolov a vsetky VarInfo a FuncInfo ktore vytvorila
void symtable_free(SymTable* table);

// otvori novy page platnosti
int symtable_enter_scope(SymTable* table, bool is_function);

// zavrie top page, jeho premenne prestanu byt viditelne
void symtable_leave_scope(SymTable* table);

// zadefinuje premennu na top page
int symtable_define_variable(SymTable* table, const char* name, DataType type, bool is_mutable, VarInfo** out);

// najde premennu od najvnutornejsieho rozsahu smerom von
VarInfo* symtable_lookup_variable(const SymTable* table, const char* name);

// zadefinuje funkciu bez parametrov, s navratovym typom TYPE_UNKNOWN
int symtable_define_function(SymTable* table, const char* name, FuncInfo** out);

// prida funkcii dalsi parameter
int symtable_function_add_param(FuncInfo* function, const char* name, DataType type);

// najde funkciu podla mena, vrati NULL ak neexistuje
FuncInfo* symtable_lookup_function(const SymTable* table, const char* name);

#endif
