// Projekt: prekladac IFJ26
// Subor: symtable.c
// Autor: Michal Širilla (xsirilm00)

#include "symtable.h"
#include "hashtable.h"

#include <stddef.h>
#include <stdlib.h>
#include <string.h>

struct SymTable {
    HashTable* functions;
    Scope* current_top;
    VarInfo* all_variables;   // vsetky premenne ake kedy vznikli
    FuncInfo* all_functions;  // vsetky funkcie
    int next_id;
};

typedef struct Scope {
    HashTable* variables;
    bool is_function;
    struct Scope* parent;
} Scope;


// pomocna funkcia ktora vrati novu dynamicky alokovanu kopiu textu
static char* copy_string(const char* str)
{
    if (str == NULL) {
        return NULL;
    }

    char* copy = malloc(strlen(str) + 1);
    if (copy == NULL) {
        return NULL;
    }

    strcpy(copy, str);
    return copy;
}
// vytvori prazdnu tabulku symbolov, pri chybe alokacie vrati NULL
SymTable* symtable_create(void)
{
    SymTable* table = malloc(sizeof(SymTable));
    if (table == NULL) {
        return NULL;
    }

    table->functions = ht_create();
    if (table->functions == NULL) {
        free(table);
        return NULL;
    }

    table->current_top = NULL;
    table->all_variables = NULL;
    table->all_functions = NULL;
    table->next_id = 0;

    return table;
}

// uvolni tabulku symbolov a vsetky VarInfo a FuncInfo ktore vytvorila
void symtable_free(SymTable* table)
{
    if (table == NULL) {
        return;
    }

    // zavrie vsetky pripadne otvorene pages
    while (table->current_top != NULL) {
        symtable_leave_scope(table);
    }
    // uvolni hashovaciu tabulku funkcii
    ht_free(table->functions);

    // uvolni zretazeny zoznam vsetkych premennych
    VarInfo* var = table->all_variables;
    while (var != NULL) {
        VarInfo* next_var = var->next; //ulozi dalsi prvok pred uvolnenim 
        free(var->name);
        free(var);
        var = next_var;
    }

    // uvolni zretazeny zoznam vsetkych funkcii
    FuncInfo* func = table->all_functions;
    while (func != NULL) {
        FuncInfo* next_func = func->next;
        free(func->name);
        for (int i = 0; i < func->param_count; i++) {
            free(func->param_names[i]);
        }
        free(func->param_names);
        free(func->param_types);

        free(func);
        func = next_func;
    }
    free(table);
}

// otvori novy rozsah platnosti, vrati 0 alebo 99 pri chybe alokacie
int symtable_enter_scope(SymTable* table, bool is_function)
{
    if (table == NULL) {
        return ERR_INTERNAL;
    }

    // vytvori novu stranku
    Scope* new_scope = malloc(sizeof(Scope));
    if (new_scope == NULL) {
        return ERR_INTERNAL;
    }

    // vytvori pre nu prazdnu hashovaciu tabulku
    new_scope->variables = ht_create();
    if (new_scope->variables == NULL) {
        free(new_scope);
        return ERR_INTERNAL;
    }

    // nastavi jej vlastnosti a polozi nad current_top
    new_scope->is_function = is_function;
    new_scope->parent = table->current_top;
    table->current_top = new_scope;

    return 0;
}

// zavrie najvnutornejsi rozsah, jeho premenne prestanu byt viditelne
void symtable_leave_scope(SymTable* table)
{
    if (table == NULL || table->current_top == NULL) {
        return; 
    }
    Scope* top_scope = table->current_top;
    table->current_top = top_scope->parent;

    ht_free(top_scope->variables);
    free(top_scope);
}

// zadefinuje premennu v najvnutornejsom rozsahu
int symtable_define_variable(SymTable* table, const char* name, DataType type, bool is_mutable, VarInfo** out)
{
    if (table == NULL || table->current_top == NULL) {
        return ERR_INTERNAL;
    }

    // skontroluje ci premenna s tymto menom uz neexistuje v tomot rozsahu
    if (ht_find(table->current_top->variables, name) != NULL) {
        return 4;
    }

    VarInfo* var = malloc(sizeof(VarInfo));
    if (var == NULL) {
        return ERR_INTERNAL;
    }
    var->name = copy_string(name);

    if (var->name == NULL) {
        free(var);
        return ERR_INTERNAL;
    }

    // vlozi premennu do hashovacej tabulky aktualneho rozsahu
    if (!ht_insert(table->current_top->variables, name, var)) {
        free(var->name);
        free(var);
        return ERR_INTERNAL;
    }

    // vyplni udaje o premennej
    var->type = type;
    var->is_mutable = is_mutable;
    var->id = table->next_id++;
    var->next = table->all_variables;
    table->all_variables = var;
    if (out != NULL) {
        *out = var;
    }

    return 0;
}

// najde premennu od najvnutornejsieho rozsahu smerom von
VarInfo* symtable_lookup_variable(const SymTable* table, const char* name)
{
    if (table == NULL || name == NULL) {
        return NULL;
    }

    // prechadza stranky od current_top smerom dole
    Scope* scope = table->current_top;
    while (scope != NULL) {
        VarInfo* found = ht_find(scope->variables, name);
        if (found != NULL) {
            return found;
        }
        if (scope->is_function) {
            break;
        }
        scope = scope->parent;
    }
    return NULL;
}

// zadefinuje funkciu bez parametrov, s navratovym typom TYPE_UNKNOWN
int symtable_define_function(SymTable* table, const char* name, FuncInfo** out)
{
    if (table == NULL || name == NULL) {
        return ERR_INTERNAL;
    }

    // skontroluje ci funkcia s tymto menom uz neexistuje
    if (ht_find(table->functions, name) != NULL) {
        return ERR_REDEFINITION;
    }

    FuncInfo* func = malloc(sizeof(FuncInfo));
    if (func == NULL) {
        return ERR_INTERNAL;
    }
    func->name = copy_string(name);
    if (func->name == NULL) {
        free(func);
        return ERR_INTERNAL;
    }

    // pociatocne hodnoty, zvysok doplni semantic.c
    func->return_type = TYPE_UNKNOWN;
    func->has_explicit_return_type = false;
    func->param_count = 0;
    func->param_names = NULL;
    func->param_types = NULL;
    func->is_main = false;
    func->is_builtin = false;
    func->state = FUNC_NOT_CHECKED;
    func->node = NULL;

    // vlozi funkciu do hashovacej tabulky funkcii
    if (!ht_insert(table->functions, name, func)) {
        free(func->name);
        free(func);
        return ERR_INTERNAL;
    }

    // zaradi ju do zoznamu vsetkych funkcii pre symtable_free
    func->next = table->all_functions;
    table->all_functions = func;
    if (out != NULL) {
        *out = func;
    }

    return ERR_OK;
}

// prida funkcii dalsi parameter
int symtable_function_add_param(FuncInfo* function, const char* name, DataType type)
{
    if (function == NULL || name == NULL) {
        return ERR_INTERNAL;
    }

    // skontroluje ci funkcia parameter s tymto menom uz nema
    for (int i = 0; i < function->param_count; i++) {
        if (strcmp(function->param_names[i], name) == 0) {
            return ERR_REDEFINITION;
        }
    }

    size_t new_count = (size_t)function->param_count + 1;

    // zvacsi pole mien o jedno miesto, realloc(NULL, ...) sa sprava ako malloc
    char** names = realloc(function->param_names, new_count * sizeof(char*));
    if (names == NULL) {
        return ERR_INTERNAL;
    }
    function->param_names = names;

    // zvacsi pole typov o jedno miesto
    DataType* types = realloc(function->param_types, new_count * sizeof(DataType));
    if (types == NULL) {
        return ERR_INTERNAL;
    }
    function->param_types = types;

    char* name_copy = copy_string(name);
    if (name_copy == NULL) {
        return ERR_INTERNAL;
    }

    // param_count sa zvysi az ked sa vsetko podarilo
    function->param_names[function->param_count] = name_copy;
    function->param_types[function->param_count] = type;
    function->param_count++;

    return ERR_OK;
}

// najde funkciu podla mena, vrati NULL ak neexistuje
FuncInfo* symtable_lookup_function(const SymTable* table, const char* name)
{
    if (table == NULL || name == NULL) {
        return NULL;
    }

    return ht_find(table->functions, name);
}
