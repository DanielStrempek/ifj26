// Projekt: prekladac IFJ26
// Subor: main.c
// Autor: Daniel Strempek (xstremd00)
// Autor: Adrián Staník (xstania00)

#include <stdio.h>
#include "generator.h"

#include "generator.h"
#include "parser.h"
#include "semantic.h"

// precita program v jazyku IFJ26 zo standardneho vstupu
// a na standardny vystup vypise jeho preklad do IFJcode26
// vrati 0 alebo kod prvej najdenej chyby
int main(void)
{
    // lexikalna a syntakticka analyza vytvori strom programu
    AstNode* program = NULL;
    int result = parser_parse(&program);
    if (result != 0) {
        return result;
    }

    SymTable* table = symtable_create();
    if (table == NULL) {
        fputs("Interna chyba prekladaca: nedostatok pamate\n", stderr);
        ast_free(program);
        return 99;
    }

    // semanticka kontrola a kod iba pre spravny program
    result = semantic_analyze(program, table);
    if (result == 0) {
        result = gen_program(program);
    }

    symtable_free(table);
    ast_free(program);
    return result;
}
