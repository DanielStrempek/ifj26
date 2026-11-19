/*
 * Projekt: Prekladac IFJ26
 * Subor:   parser.c 
 * Autor:   xsladed00 David Sládek
*/
#include "parser.h"

#include <stdio.h>
#include <stdlib.h> 
#include <string.h>

//cislo riadku akt tokenu pre vyt AST uzla 
#define LINE(p) ( (size_t)(p)->token.line) 

// pri chybe hned ukonci akt krok parsovania 
#define TRY(call)                                                                                                   \
    do                                                                                                              \
    {                                                                                                               \
        ParserResult try_rc_ = (call);                                                                              \
        if (try_rc_ != PARSER_OK)                                                                                   \
        {                                                                                                           \
            return try_rc_;                                                                                         \
        }                                                                                                           \
    } while (0)

//
//              praca s tokenmi
//

//spolocne hlsenie chyby pri nedostatku pamate 
static ParserResult internal_error(void) 
{
    fputs ("Interna chyba prekladaca: nedostatok pamate\n", stderr);
    return PARSER_ERROR_INTERNAL;
}  

// nacita token a prevedie chyby scanera na chyby parsera
static ParserResult read_token(Parser *p)
{
    p->token.text = NULL;
    int rc = get_token(&p->token);
    if (rc == 0)
    {
        return PARSER_OK;
    }

    // Pri chybe text spravuje scanner nesmie ho tu uvolnit 2. krat
    p->token.type = TOKEN_EOF;
    p->token.text = NULL;
    return rc == 1 ? PARSER_ERROR_LEXICAL : internal_error(); 
}

ParserResult parser_init (Parser *p)
{
    memset(p, 0, sizeof(*p));
    p->token.type = TOKEN_EOF;
    return read_token(p); 
}

void parser_free(Parser *p)
{
    free(p->token.text);
    p->token.text = NULL; 
}
 
ParserResult parser_advance(Parser *p)
{
    p->after_dedent = p->token.type == TOKEN_DEDENT;
    free(p->token.text);
    p->token.text = NULL; 
    return read_token (p);
}

bool parser_check (const Parser *p, TokenType type)
{
    return p->token.type == type;
}

bool parser_check_word(const Parser *p, const char *word) 
{
    return p->token.type == TOKEN_IDENTIFIER && p->token.text != NULL && strcmp(p->token.text, word) == 0;
}

ParserResult parser_error (const Parser *p, const char *message) 
{
    fprintf(stderr, "Syntakticka chyba na riadku %d: %s\n", p->token.line, message);
    return PARSER_ERROR_SYNTAX;
}

ParserResult parser_expect(Parser *p, TokenType type, const char *what)
{
    if (p->token.type != type)
    {
        fprintf(stderr, "Syntakticka chyba na riadku %d: ocakavane %s\n", p->token.line, what);
        return PARSER_ERROR_SYNTAX; 
    }
    return parser_advance (p);
}

//
//      pomocne funkcie
//


//Mozne zaciatky vyrazu okrem identifikatora

static bool starts_expr(TokenType type)
{
    switch (type) 
    {
    case TOKEN_INT:
    case TOKEN_FLOAT:
    case TOKEN_STRING:
    case TOKEN_KW_TRUE:
    case TOKEN_KW_FALSE:
    case TOKEN_LPAREN:
    case TOKEN_MINUS:
    case TOKEN_NOT:
        return true;
    default:
        return false;
    }
}

//FIRST mnozina pre vyraz, volanie, if vyraz
static bool starts_value (TokenType type)
{
    return type == TOKEN_IDENTIFIER || type == TOKEN_KW_IF || starts_expr(type);
}

// prida AST uzol do zoznam pri chybe ho uvolni
static ParserResult push(AstNodeList *list, AstNode *node) 
{
    if (!ast_node_list_push (list, node)   )
    {
        ast_free(node);
        return internal_error ();
    }
    return PARSER_OK;
}

//skopiruje meno aktualneho identifikatora a spracuje dalsi token
static ParserResult take_identifier(Parser *p,  char **out, const char *what)
{
    *out = NULL;
    if (!parser_check (p, TOKEN_IDENTIFIER))
    {
        fprintf(stderr, "Syntakticka chyba na riadku %d: ocakavane %s\n", p->token.line, what);
        return PARSER_ERROR_SYNTAX;
    }

    *out = ast_copy_string(p->token.text);
    if (*out == NULL)
    {
        return internal_error();
    }

    ParserResult rc = parser_advance(p);
    if (rc != PARSER_OK)
    {
        free(*out);
        *out = NULL;
    }
    return rc;
}

//Vytvori AST_IDENTIFIER a prevezme meno
static AstNode *identifier_from_name(char *name, size_t line)
{
    AstNode *node = ast_new (AST_IDENTIFIER, line, 0);
    if (node == NULL)
    {
        free(name) ;
        return NULL;
    }
    node->as.identifier.name = name;
    return node;
}

//zo samostatneho vyrazu alebo volnia vyt prikaz AST_EXPR_STMT
static ParserResult wrap_expr_stmt (AstNode *expr, AstNode **out)
{
    AstNode *node = ast_new (AST_EXPR_STMT, expr->line, expr->column);
    if (node == NULL)
    {
        ast_free(expr);
        return internal_error ();
    }
    node->as.expr_stmt.expression = expr;
    *out = node; 
    return PARSER_OK;

}

//konc ciarku povoli iba pred ) kt je na dalsom riadku
//scanner v zatvorkach vynechava EOL kvoli tomu porovnavame cisla riadkov 
static ParserResult parse_comma(Parser *p, bool *closed)
{
    *closed = false;
    int comma_line = p->token.line;
    TRY(parser_advance(p));

    if (!parser_check (p, TOKEN_RPAREN))
    {
        return PARSER_OK;
    }
    if (p->token.line == comma_line) 
    {
        return parser_error(p, "koncova ciarka je povolena, len ak je ')' na dalsom riadku");
    }
    *closed = true;
    return PARSER_OK; 
}

//umoznuje 'else' na dalsom riadku po jednoriadkovom if
static ParserResult eol_before_else (Parser *p, bool *line_ended)
{
    if (!parser_check(p, TOKEN_EOL))
    {
        return PARSER_OK;
    }
    *line_ended =  true;
    return parser_advance(p);
}

//
//      deklaracia funkcii pre neterminaly gramatiky
//

static ParserResult parse_program(Parser *p, AstNode **out);
static ParserResult parse_prolog(Parser *p);
static ParserResult parse_func(Parser *p, AstNode **out) ;
static ParserResult parse_param_list(Parser *p, AstNodeList *params) ;
static ParserResult parse_param (Parser *p, AstNode **out);
static ParserResult parse_type_opt(Parser *p, AstType *type); 
static ParserResult parse_type(Parser *p, AstType *type);
static ParserResult parse_block (Parser *p, AstNode **out); 
static ParserResult parse_line (Parser *p, AstNodeList *stats);
static ParserResult parse_simple_n(Parser *p, AstNodeList *stats) ;
static ParserResult parse_end (Parser *p);
static ParserResult parse_simple (Parser *p, AstNode **out);
static ParserResult parse_var_decl(Parser *p, AstNode **out) ;
static ParserResult parse_return(Parser *p, AstNode **out); 
static ParserResult parse_expr_or_call(Parser *p, AstNode **out);
static ParserResult parse_call(Parser *p, char *name, size_t line, AstNode **out);
static ParserResult parse_arg_list(Parser *p, AstNodeList *args) ; 
static ParserResult parse_term (Parser *p, AstNode **out);
static ParserResult parse_if_stmt(Parser *p, AstNode **out, bool *line_ended);
static ParserResult parse_branch (Parser *p, AstNode **out, bool *line_ended);
static ParserResult parse_value_branch (Parser *p, AstNode **out) ; 
static ParserResult parse_while(Parser *p, AstNode **out);
static ParserResult parse_for(Parser *p, AstNode **out, bool *line_ended);
static ParserResult parse_gen(Parser *p, AstNode *node);
static ParserResult parse_guards(Parser *p, AstNode *node, bool multiline);
static ParserResult parse_body (Parser *p, AstNode **out, bool *line_ended);


//
//      verejne rozhranie
//

ParserResult parser_parse (AstNode **out_program)
{
    *out_program = NULL;

    Parser p;
    ParserResult rc = parser_init(&p);
    if (rc == PARSER_OK)
    {
        rc = parse_program (&p, out_program) ;
    }
    parser_free(&p);
    return rc; 
}

//
//          program a funckie
//

//pravidla 1, 3 prolog a zoznam definicii funkcii az po EOF
static ParserResult parse_program(Parser *p, AstNode **out)
{
    *out = NULL;
    TRY(parse_prolog(p));

    AstNode *node = ast_new(AST_PROGRAM, LINE(p), 0) ;
    if (node == NULL)
    {
        return internal_error ();
    }

    ParserResult rc = PARSER_OK;
    while (rc == PARSER_OK && (parser_check(p, TOKEN_KW_DEF) || parser_check(p, TOKEN_AT_MAIN)))
    {
        AstNode *func = NULL;
        rc = parse_func (p, &func);
        if (rc == PARSER_OK)
        {
            rc = push(&node->as.program.functions, func);
        }
    }

    if (rc == PARSER_OK && !parser_check (p, TOKEN_EOF))
    {
        rc = parser_error (p, "na najvyssej urovni moze byt len definicia funkcie");
    }

    if (rc != PARSER_OK) 
    {
        ast_free(node); 
        return rc; 
    }
    *out = node; 
    return PARSER_OK; 
}

//pravidlo 2; povinny prolog import ifj26.*
static ParserResult parse_prolog(Parser *p) 
{
    TRY(parser_expect (p, TOKEN_KW_IMPORT, "prolog 'import ifj26.*'"));
    if (!parser_check_word(p, "ifj26"))
    {
        return parser_error(p, "v prologu ocakavane 'ifj26'"); 
    }
    TRY( parser_advance(p));
    TRY( parser_expect(p, TOKEN_DOT, "'.' v prologu")); 
    TRY(parser_expect(p, TOKEN_MUL, "'*' v prologu")); 
    return parser_expect(p, TOKEN_EOL, "koniec riadku za prologom");
}

// Pravidla 4-6 a 13; hlavicka funkcie @main a dva tvary tela
static ParserResult parse_func(Parser *p, AstNode **out)
{
    *out = NULL;
    AstNode *node = ast_new(AST_FUNC, LINE(p), 0);
    if (node == NULL)
    {
        return internal_error ();
    }
 
    ParserResult rc = PARSER_OK;
    if (parser_check(p, TOKEN_AT_MAIN))
    {
        node->as.function.is_main = true;
        rc = parser_advance(p);
        if (rc == PARSER_OK && parser_check(p, TOKEN_EOL) )
        {
            rc = parser_advance(p);
        } 

    }
 
    if (rc == PARSER_OK)
    {
        rc = parser_expect(p, TOKEN_KW_DEF, "'def'");
    }
    if(rc == PARSER_OK) 
    {
        rc = take_identifier(p, &node->as.function.name, "meno funkcie");
    }
    if (rc == PARSER_OK)
    {
        rc = parser_expect (p, TOKEN_LPAREN, "'(' za menom funkcie");
    }
    if (rc == PARSER_OK)
    {
        rc = parse_param_list (p, &node->as.function.params);
    }
    if (rc == PARSER_OK)
    {
        rc = parser_expect(p, TOKEN_RPAREN, "')' za parametrami");
    }
    if (rc == PARSER_OK)
    {
        rc = parse_type_opt(p, &node->as.function.return_type);
    }
    if (rc == PARSER_OK)
    {
        rc = parser_expect (p, TOKEN_ASSIGN, "'=' za hlavickou funkcie");
    }
    if (rc == PARSER_OK)
    {
        if (parser_check(p, TOKEN_EOL) )
        {
            rc = parse_block(p, &node->as.function.body);
        }
        else
        {
            rc = parse_expr_or_call(p, &node->as.function.body); 
        }
    }
    if (rc == PARSER_OK )
    {
        rc = parse_end (p);
    }

    if (rc != PARSER_OK)
    {
        ast_free(node);
        return rc;
    }
    *out = node;
    return PARSER_OK; 
}

//pravidla 7-9    zoznam parametrov prazdnyzoznam aj koncova ciarka
static ParserResult parse_param_list (Parser *p, AstNodeList *params)
{
    if (parser_check (p, TOKEN_RPAREN))
    {
        return PARSER_OK;
    }

    for (;;)
    {
        AstNode *param = NULL;
        TRY(parse_param(p, &param));
        TRY( push(params, param));

        if (!parser_check (p, TOKEN_COMMA))
        {
            return PARSER_OK; 
        } 
        bool closed = false;
        TRY(parse_comma(p, &closed));
        if (closed)
        {
            return PARSER_OK;
        }
    }
}

// Pravidlo 10; param musi mat meno a aj typ
static ParserResult parse_param(Parser *p,  AstNode **out)
{
    *out = NULL;
    AstNode *node = ast_new (AST_PARAM, LINE(p), 0); 
    if (node == NULL)
    { 
        return internal_error();
    }

    ParserResult rc = take_identifier(p, &node->as.param.name, "meno parametra");
    if (rc == PARSER_OK)
    {
        rc = parser_expect (p, TOKEN_COLON, "':' za menom parametra");
    }
    if (rc == PARSER_OK) 
    {
        rc = parse_type(p, &node->as.param.type);
    } 

    if (rc != PARSER_OK)
    { 
        ast_free(node);
        return rc;
    }
    *out = node;
    return PARSER_OK ;
}

//pravidlo 11; ak typ chyba, zostava AST_TYPE_NONE
static ParserResult parse_type_opt(Parser *p, AstType *type)
{
    *type = AST_TYPE_NONE;
    if (!parser_check(p, TOKEN_COLON))
    {
        return PARSER_OK;
    }
    TRY(parser_advance (p));
    return parse_type(p, type) ;
}

//pravidlo 12; prevod typov jazyka na typy AST
static ParserResult parse_type(Parser *p, AstType *type)  
{
    switch(p->token.type)
    {
    case TOKEN_KW_INT:
        *type = AST_TYPE_INT;
        break;
    case TOKEN_KW_DOUBLE:
        *type = AST_TYPE_DOUBLE;
        break;
    case TOKEN_KW_STRING:
        *type = AST_TYPE_STRING; 
        break;
    case TOKEN_KW_UNIT: 
        *type = AST_TYPE_UNIT;
        break; 
    case TOKEN_KW_BOOLEAN:
        *type = AST_TYPE_BOOL;
        break;
    default:
        return parser_error(p, "ocakavany typ (Int, Double, String, Unit, Boolean)");
    }
    return parser_advance(p);
}

//
//          bloky a riadky
//


//pravidla 14-16; blok zacina odsadenim a na konci DEDENT
static ParserResult parse_block (Parser *p, AstNode **out)
{
    *out = NULL;
    AstNode *node = ast_new(AST_BLOCK, LINE(p), 0);
    if (node == NULL)
    {
        return internal_error ( );
    }

    ParserResult rc = parser_expect(p, TOKEN_EOL, "koniec riadku pred blokom");
    if (rc == PARSER_OK)
    {
        rc = parser_expect(p, TOKEN_INDENT, "odsadeny blok") ;
    }

    // blok mmusi mat aspon jeden riadok
    if (rc == PARSER_OK)
    {
        do
        {
            rc = parse_line(p, &node->as.block.statements);
        } while(rc == PARSER_OK && !parser_check(p, TOKEN_DEDENT) );
    }

    if (rc == PARSER_OK)
    {
        rc = parser_expect(p, TOKEN_DEDENT, "koniec bloku");
    }

    if (rc != PARSER_OK)
    {
        ast_free(node);
        return rc;
    }

    *out = node;
    return PARSER_OK;
}

//pravidla 17-20; podla prveho tokenu rozpozna druh prikazu
// jednotlive prikazy pridava do zoznamu v AST_BLOCK
static ParserResult parse_line (Parser *p, AstNodeList *stats)
{
    AstNode *stmt = NULL;
    bool line_ended = false;    //if/for mohol spotrebovat EOL

    switch (p->token.type)
    {
    case TOKEN_KW_WHILE: 
        TRY(parse_while(p, &stmt)); 
        TRY(push(stats, stmt)); 
        return parse_end(p); 

    case TOKEN_KW_IF:
        TRY(parse_if_stmt(p, &stmt, &line_ended) );
        break;

    case TOKEN_KW_FOR: 
        TRY(parse_for(p, &stmt, &line_ended ));
        break;

    case TOKEN_MINUS :
    case TOKEN_NOT:
        // logicky riadok nemoze zacinat operatorom
        return parser_error(p, "logicky riadok nemoze zacinat operatorom");

    default:
        TRY(parse_simple (p, &stmt));
        break;
    }

    TRY(push( stats, stmt)); 
    if (line_ended)
    {
        return PARSER_OK;
    }
    return parse_simple_n (p, stats); 
}

//pravidlo 21: viac prikazov na jednom riadku moze byt oddelenych ';'  
//po  DEDENT sa uz nepokracuje v tom istom riadku
static ParserResult parse_simple_n(Parser *p, AstNodeList *stats) 
{
    while (!p->after_dedent && parser_check (p, TOKEN_SEMICOLON))
    {
        TRY(parser_advance(p));

        AstNode *stmt = NULL; 
        TRY(parse_simple(p, &stmt));
        TRY(push(stats, stmt));
    } 
    return parse_end(p);
}

//pravidlo 22 riadok koncu EOL po dedent moze byt aj EOL
static ParserResult parse_end (Parser *p) 
{
    if (parser_check(p, TOKEN_EOL))
    {
        return parser_advance(p );
    }
    if (p->after_dedent)
    {
        return PARSER_OK;
    }
    return parser_error (p, "ocakavany koniec riadku");  
}

//
//          jednoduche prikazy
//

//Pravidla 23-30; deklaracia, return, priradenie, volanie, vyraz
// pri identifikatore rozhoduje az asledujuci token
static ParserResult parse_simple (Parser *p, AstNode **out)
{
    *out = NULL;

    switch (p->token.type)
    {
    case TOKEN_KW_VAL:
    case TOKEN_KW_VAR:
        return parse_var_decl(p, out);

    case TOKEN_KW_RETURN:
        return parse_return(p, out);

    case TOKEN_IDENTIFIER:
        break;

    default:
        if (starts_expr(p->token.type))
        {
            AstNode *expr = NULL;
            TRY(expr_parse(p, NULL, &expr));
            return wrap_expr_stmt(expr, out); 
        }
        return parser_error(p, "ocakavany prikaz");
    } 

    //Identiikator moze zacinat priradenie, volanie aj vyraz
    size_t line = LINE(p);
    char *name = NULL;
    TRY(take_identifier (p, &name, "identifikator")); 


    //za menom nasleduje = tak to je priradenie
    if (parser_check(p, TOKEN_ASSIGN))
    {
        AstNode *node = ast_new(AST_ASSIGN, line, 0);
        if (node == NULL) 
        {
            free(name);
            return internal_error();
        } 
        node->as.assign.name = name; 

        ParserResult rc = parser_advance(p);
        if (rc == PARSER_OK)
        {
            rc = parse_expr_or_call (p, &node->as.assign.value);
        }
        if (rc != PARSER_OK)
        {
            ast_free (node);
            return rc; 
        }
        *out = node;
        return PARSER_OK;
    }

    // Za menom nasleduje ( --> volanie funckie
    AstNode *expr = NULL;
    if (parser_check (p, TOKEN_LPAREN))
    {
        TRY(parse_call (p, name, line, &expr));
        return wrap_expr_stmt(expr, out) ;
    }

    // inak odovzdavame identifikator parseru
    AstNode *first = identifier_from_name(name, line);
    if (first == NULL)
    {
        return internal_error();
    }
    TRY (expr_parse (p, first, &expr));
    return wrap_expr_stmt (expr, out);
}

// pravidla 23 a 24 val je nemenna var menitelna premenna
static ParserResult parse_var_decl (Parser *p, AstNode **out)
{
    *out = NULL;
    AstNode *node = ast_new(AST_VAR_DECL, LINE(p), 0 ) ;
    if (node == NULL)
    {
        return internal_error();
    }
    node->as.var_decl.is_mutable = parser_check(p, TOKEN_KW_VAR);

    ParserResult rc = parser_advance(p);
    if (rc == PARSER_OK)
    {
        rc = take_identifier(p, &node->as.var_decl.name, "meno premennej");
    }
    if (rc == PARSER_OK)
    {
        rc = parse_type_opt (p, &node->as.var_decl.declared_type);
    }
    if (rc == PARSER_OK)
    {
        rc = parser_expect (p, TOKEN_ASSIGN,  "'=' a inicializacia premennej");
    }
    if (rc == PARSER_OK)
    {
        rc = parse_expr_or_call(p, &node->as.var_decl.initializer); 
    }

    if (rc != PARSER_OK)
    {
        ast_free (node); 
        return rc;
    }
    *out = node;
    return PARSER_OK;
}

//pravidla 25, 31 return aj bez navratovej hodnoty
static ParserResult parse_return (Parser *p, AstNode **out)
{
    *out = NULL;
    AstNode *node = ast_new (AST_RETURN, LINE(p), 0);
    if (node == NULL)
    {
        return internal_error();
    }

    ParserResult rc = parser_advance (p);
    if (rc == PARSER_OK && starts_value(p->token.type))
    {
        rc = parse_expr_or_call (p, &node->as.return_stmt.value);
    }

    if (rc != PARSER_OK)
    {
        ast_free (node) ;
        return rc;
    }
    *out = node;
    return PARSER_OK ;
}

//
//      Hodnoty, volania a argumenty
//

//pravidla 32-35; rozlisenie if vyrazu, volania a bezneho vyrazu
static ParserResult parse_expr_or_call(Parser *p, AstNode **out)  
{
    *out = NULL;

    if (parser_check (p, TOKEN_KW_IF))
    {
        return parse_if_expr (p, out);
    }

    if (starts_expr (p->token.type))
    {
        return expr_parse(p, NULL, out); 
    }

    if (!parser_check(p, TOKEN_IDENTIFIER))
    {
        return parser_error(p, "ocakavany vyraz alebo volanie funkcie");
    }

    size_t line = LINE (p);
    char *name = NULL;
    TRY(take_identifier(p, &name, "identifikator"));

    if (parser_check (p, TOKEN_LPAREN))
    {
        return parse_call(p, name, line, out);
    }

    AstNode *first = identifier_from_name(name, line);
    if (first == NULL)
    {
        return internal_error ();
    }
    return expr_parse(p, first, out);
}

//vytvori volanie funckie meno prevezme vytvoreny AST uzol
static ParserResult parse_call (Parser *p, char *name, size_t line, AstNode **out)
{
    *out = NULL;
    AstNode *node = ast_new (AST_CALL, line, 0);
    if (node == NULL)
    {
        free(name);
        return internal_error(); 
    }
    node->as.call.callee = name;

    ParserResult rc = parser_expect(p, TOKEN_LPAREN, "'('"); 
    if (rc == PARSER_OK)
    {
        rc = parse_arg_list (p, &node->as.call.args);
    }
    if (rc == PARSER_OK)
    {
        rc = parser_expect(p, TOKEN_RPAREN, "')' za argumentmi"); 
    }

    if (rc != PARSER_OK)
    {
        ast_free (node);
        return rc ;
    }
    *out = node;
    return PARSER_OK;
}

//pravidla 48-50 argumenty oddelene ciarkou povoleny aj prazdny zoznam
static ParserResult parse_arg_list(Parser *p, AstNodeList *args) 
{
    if (parser_check (p, TOKEN_RPAREN))
    {
        return PARSER_OK;
    }

    for (;;)
    {
        AstNode *arg = NULL;
        TRY(parse_term(p, &arg));
        TRY(push (args, arg));

        if (!parser_check(p, TOKEN_COMMA))
        {
            return PARSER_OK;
        }
        bool closed = false;
        TRY(parse_comma (p, &closed));
        if (closed)
        {
            return PARSER_OK;
        }
    }
}

//Pravidla 51,54 argument je jednoduchy term nie lubovolny vyraz
static ParserResult parse_term (Parser *p, AstNode **out)
{
    *out = NULL;
    size_t line = LINE(p);
    AstNode *node = NULL;

    switch (p->token.type)
    {
    case TOKEN_IDENTIFIER:
        node = ast_new_identifier(p->token.text, line, 0);
        break;
    case TOKEN_INT:
        node = ast_new_int((int64_t)p->token.int_value, line, 0);
        break;
    case TOKEN_FLOAT:
        node = ast_new_double (p->token.float_value, line, 0);
        break;
    case TOKEN_STRING:
        node = ast_new_string (p->token.text, line, 0); 
        break;
    case TOKEN_KW_TRUE:
    case TOKEN_KW_FALSE:
        node = ast_new_bool(parser_check(p, TOKEN_KW_TRUE), line, 0); 
        break;

    case TOKEN_LPAREN:
        // () je literal typu Unit
        TRY(parser_advance(p));
        TRY(parser_expect(p, TOKEN_RPAREN, "')' (argument moze byt len term alebo ())"));
        node = ast_new_unit(line, 0);
        if (node == NULL)
        {
            return internal_error();
        }
        *out = node;
        return PARSER_OK;

    case TOKEN_MINUS:
        // zaporna konstanta sa ulozi ako jeden literal
        TRY(parser_advance(p) );
        if (parser_check(p, TOKEN_INT))
        {
            node = ast_new_int (-(int64_t)p->token.int_value, line, 0);
        }
        else if (parser_check (p, TOKEN_FLOAT))
        {
            node = ast_new_double(-p->token.float_value, line, 0);
        }
        else
        {
            return parser_error(p, "za '-' v argumente ocakavany ciselny literal");
        }
        break;

    default:
        return parser_error (p, "ocakavany argument (identifikator alebo literal)");
    }

    if (node == NULL)
    {
        return internal_error() ;
    }


    ParserResult rc = parser_advance(p);
    if (rc != PARSER_OK)
    {
        ast_free(node);
        return  rc;
    }
    *out = node;
    return PARSER_OK;
}

//
//      if
//

//pravidla 36-37 prikaz if kde else patri najblizsiemu if
// line_ended --> funckia spotrebovala EOL
static ParserResult parse_if_stmt (Parser *p, AstNode **out, bool *line_ended)
{
    *out = NULL;
    *line_ended = false;
    AstNode *node = ast_new(AST_IF, LINE(p), 0);
    if (node == NULL)
    {
        return internal_error ();
    }
    node->as.if_node.is_expression = false;

    bool ended = false;
    ParserResult rc = parser_advance (p);
    if (rc == PARSER_OK)
    {
        rc = expr_parse(p, NULL, &node->as.if_node.condition);
    }
    if (rc == PARSER_OK)
    {
        rc = parser_expect (p, TOKEN_KW_THEN, "'then' za podmienkou");
    }
    if (rc == PARSER_OK)
    {
        rc =  parse_branch (p, &node->as.if_node.then_branch, &ended);
    }
    if (rc == PARSER_OK && !ended)
    {
        rc = eol_before_else(p, &ended);
    }
    if (rc == PARSER_OK && parser_check (p, TOKEN_KW_ELSE))
    {
        rc = parser_advance(p);
        if (rc == PARSER_OK)
        {
            //koniec riadku urci vetva za else
            rc = parse_branch(p, &node->as.if_node.else_branch, &ended);
        }
    }

    if (rc != PARSER_OK)
    {
        ast_free(node);
        return rc;
    }

    *out = node;
    *line_ended = ended;
    return PARSER_OK;
}

//Pravidlo 38 vetva moze byt blok dalsi if alebo jednoduchy prikaz
static ParserResult parse_branch (Parser *p, AstNode **out, bool *line_ended)
{
    *line_ended = false;
    if (parser_check(p, TOKEN_EOL))
    {
        return parse_block(p, out);
    }
    if (parser_check (p, TOKEN_KW_IF))
    {
        return parse_if_stmt (p, out, line_ended);
    }
    return parse_simple (p, out); 
}

//pravidlo 52 if ako vyraz musi mat else vetvu
ParserResult parse_if_expr (Parser *p, AstNode **out)
{
    *out = NULL;
    AstNode *node = ast_new(AST_IF, LINE(p), 0);
    if (node == NULL)
    {
        return internal_error ();
    }
    node->as.if_node.is_expression = true;

    ParserResult rc = parser_expect(p, TOKEN_KW_IF, "'if'");
    if (rc == PARSER_OK)
    {
        rc = expr_parse(p, NULL, &node->as.if_node.condition);
    }
    if (rc == PARSER_OK)
    {
        rc = parser_expect (p, TOKEN_KW_THEN,  "'then' za podmienkou"); 
    }
    if (rc == PARSER_OK)
    {
        rc = parse_value_branch(p, &node->as.if_node.then_branch); 
    }
    if (rc == PARSER_OK && parser_check(p, TOKEN_EOL))
    {
        //Pri CONTROL moze byt elsena dalsom riadku
        rc = parser_advance (p);
    }
    if (rc == PARSER_OK)
    {
        rc = parser_expect(p, TOKEN_KW_ELSE, "'else' (if ako vyraz musi mat else)");
    }
    if (rc == PARSER_OK)
    {
        rc = parse_value_branch (p, &node->as.if_node.else_branch);
    }

    if (rc != PARSER_OK)
    {
        ast_free (node);
        return rc;
    }
    *out = node;
    return PARSER_OK;
}

//pravidlo 53; hodnotu vetvy tvori blok alebo volanie/vyraz
static ParserResult parse_value_branch(Parser *p, AstNode **out)
{
    if (parser_check (p, TOKEN_EOL))
    {
        return parse_block(p, out);
    }
    return parse_expr_or_call(p, out);
}

//
//      cykly
//


//Pravidlo 19 while ma podmienku a povinne odsadeny blok 
static ParserResult parse_while(Parser *p, AstNode **out)
{
    *out = NULL;
    AstNode *node = ast_new(AST_WHILE, LINE(p), 0);
    if (node == NULL)
    {
        return internal_error() ;
    }

    ParserResult rc = parser_advance(p);
    if (rc == PARSER_OK)
    {
        rc = expr_parse (p, NULL, &node->as.while_stmt.condition);
    }
    if (rc == PARSER_OK)
    {
        rc = parser_expect(p, TOKEN_KW_DO, "'do' za podmienkou cyklu");
    }
    if (rc == PARSER_OK)
    {
        rc = parse_block(p, &node->as.while_stmt.body);
    }

    if (rc != PARSER_OK)
    {
        ast_free(node);
        return rc;
    }
    *out = node ;
    return PARSER_OK;
}

// Pravidla 39-41 for podporuje jedno aj viacriadkovu hlavicku
// line_ended prenasa informaciu o EOL spotrebovanom v tele
static ParserResult parse_for(Parser *p, AstNode **out, bool *line_ended)
{
    *out = NULL;
    *line_ended = false;
    AstNode *node = ast_new (AST_FOR, LINE(p), 0);
    if (node == NULL)
    {
        return internal_error();
    }

    ParserResult rc = parser_advance(p);

    if (rc == PARSER_OK && parser_check(p, TOKEN_EOL))
    {
        // viacriadkova hlavicka
        rc = parser_advance(p);
        if (rc == PARSER_OK)
        {
            rc = parser_expect(p, TOKEN_INDENT, "odsadeny generator for");
        }
        if (rc == PARSER_OK)
        {
            rc = parse_gen(p, node);
        }
        if (rc == PARSER_OK)
        {
            rc = parser_expect (p, TOKEN_EOL, "koniec riadku za generatorom");
        }
        if (rc == PARSER_OK)
        {
            rc = parse_guards(p, node, true);
        }
        if (rc == PARSER_OK)
        {
            rc = parser_expect (p, TOKEN_DEDENT, "koniec hlavicky for (do na urovni for)");
        }
    }
    else if (rc == PARSER_OK)
    {
        // jednoriadkova hlavicka
        rc = parse_gen(p, node);
        if (rc == PARSER_OK) 
        {
            rc = parse_guards(p, node, false);
        }
    }

    if (rc == PARSER_OK)
    {
        rc = parser_expect(p, TOKEN_KW_DO, "'do'");
    }
    if (rc == PARSER_OK)
    {
        rc = parse_body(p, &node->as.for_stmt.body, line_ended);
    }

    if (rc != PARSER_OK)
    {
        ast_free(node);
        return rc;
    }
    *out = node;
    return PARSER_OK;
}

//pravidla 42-44 generator for s hranicu to alebo until
//to je vratane konca       until bez konca     by urcuje krok
static ParserResult parse_gen(Parser *p, AstNode *node)
{
    TRY(take_identifier (p, &node->as.for_stmt.iterator_name, "riadiaca premenna cyklu for"));
    TRY(parser_expect(p, TOKEN_ARROW, "'<-' za riadiacou premennou"));
    TRY(expr_parse(p, NULL, &node->as.for_stmt.from));

    if (parser_check_word(p, "to"))
    {
        node->as.for_stmt.inclusive_end = true;
        TRY(parser_advance(p));
        TRY(expr_parse(p, NULL, &node->as.for_stmt.to));

        if (parser_check_word (p, "by")) 
        {
            TRY(parser_advance(p));
            TRY(expr_parse(p, NULL, &node->as.for_stmt.step));
        }
        return PARSER_OK;
    }
 
    if (parser_check_word (p, "until"))
    {
        node->as.for_stmt.inclusive_end = false;
        TRY(parser_advance(p)); 
        return expr_parse(p, NULL, &node->as.for_stmt.to);
    }

    return parser_error(p, "ocakavane 'to' alebo 'until'");
}

// pravidla 45-46 volitelne podmienky if vo for aj na viac riadkoch
static ParserResult parse_guards(Parser *p, AstNode *node, bool multiline)
{
    while (parser_check (p, TOKEN_KW_IF))
    {
        TRY(parser_advance(p));

        AstNode *guard = NULL;
        TRY(expr_parse (p, NULL, &guard));
        TRY(push(&node->as.for_stmt.guards, guard));

        if (multiline)
        {
            TRY (parser_expect(p, TOKEN_EOL, "koniec riadku za strazou"));
        }
    }
    return PARSER_OK;
}

//Pravidlo agent 47 telo for ma rovnake moznosti ako vetva if 
static ParserResult parse_body(Parser *p, AstNode **out, bool *line_ended)
{
    return parse_branch(p, out, line_ended);
}


