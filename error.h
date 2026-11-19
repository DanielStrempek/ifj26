// Projekt: prekladac IFJ26
// Subor: error.h
// Autor: Michal Širilla (xsirilm00)

#ifndef ERROR_H
#define ERROR_H

// navratove kody prekladaca
// funkcie ich vracaju ako int rovnako ako get_token v scanner.h
enum {
    ERR_OK = 0, // vsetko v poriadku
    ERR_LEXICAL = 1, // lexikalna chyba
    ERR_SYNTAX = 2, // syntakticka chyba
    ERR_UNDEFINED = 3, // nedefinovana funkcia alebo premenna, chybajuca funkcia @main
    ERR_REDEFINITION = 4, // opakovana definicia funkcie alebo premennej
    ERR_CALL = 5, // zly pocet alebo typ argumentov, @main s parametrami
    ERR_TYPE = 6, // typova chyba
    ERR_IMMUTABLE = 7, // priradenie do val alebo do parametra
    ERR_OTHER = 10, // ostatne semanticke chyby
    ERR_INTERNAL = 99, // vnutorna chyba prekladaca, napriklad alokacia pamate
};

#endif
