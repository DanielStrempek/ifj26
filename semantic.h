// Projekt: prekladac IFJ26
// Subor: semantic.h
// Autor: Michal Širilla (xsirilm00)

#ifndef SEMANTIC_H
#define SEMANTIC_H

#include "Ast.h"
#include "symtable.h"

// zakomponovane aj BOOLTHEN a CONTROL
//
// BOOLTHEN  Boolean je plnohodnotny typ (da sa ulozit, poslat aj vratit),
//           vstavana funkcia readBoolean, if bez vetvy else, else if
// CONTROL   if pouzity ako hodnota, cyklus for

// typ vyrazu zistuje cast A (vyrazy a ich typova kontrola)
// vrati 0 a do type ulozi typ vyrazu, 3 pri neznamej premennej, 6 pri typovej chybe
// TODO (tim) dohodnut s castou A, potom tuto deklaraciu nahradi jej hlavicka
int expr_get_type(AstNode* expr, SymTable* table, DataType* type);

// skontroluje zmysel celeho programu (vsetko okrem typov vo vnutri vyrazov)
// program je koren stromu z parsera (AST_PROGRAM), table je prazdna tabulka symbolov
// do uzlov stromu zapise zistene typy (inferred_type)
int semantic_analyze(AstNode* program, SymTable* table);

#endif
