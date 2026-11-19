/*
* Projekt: Prekladac IFJ26
* Subor: parser.h
* Autor: xsladed00 David Sládek
*/
#ifndef PARSER_H
#define PARSER_H 

#include <stdbool.h>
#include "Ast.h"
#include "scanner.h"

//navratove kody zhodne s kodmi prekladaca zo specifikacie
typedef enum
{
    PARSER_OK = 0,
    PARSER_ERROR_LEXICAL = 1,  // chyba zo scannera (get_token vratil 1) 
    PARSER_ERROR_SYNTAX = 2,   // syntakticka chyba
    PARSER_ERROR_INTERNAL = 99 // chyba alokacie pamate
}ParserResult;


// stav syntaktickej analyzy zdielaju ho parser.c a expr.c
typedef struct
{
    Token token;       // aktualny token (lookahead) este nespracovany
    bool after_dedent; //posledny spracovany token bol DEDENT vid parser_advance 
} Parser;


ParserResult parser_parse (AstNode **out_program); 

ParserResult parser_init(Parser *p);

// uvolni text aktualneho tokenu; volat po skonceni analyzy aj po chybe
void parser_free(Parser *p);

ParserResult parser_advance(Parser *p);

//true ak je aktualny token daneho typu 
bool parser_check (const Parser *p, TokenType type);

bool parser_check_word(const Parser *p, const char *word); 

ParserResult parser_expect(Parser *p, TokenType type, const char *what);

ParserResult parser_error (const Parser *p, const char *message);

ParserResult parse_if_expr(Parser *p, AstNode **out); 

/*      
 * first == NULL: parsuje cely vyraz (EXPR)
 *first != NULL: pokracuje vo vyraze za uz nacitanym uzlom (EXPR_REST)
 * funkcia prebera vlastnictvo first aj pri chybe 
 */
ParserResult expr_parse(Parser *p, AstNode *first, AstNode **out) ;

#endif


