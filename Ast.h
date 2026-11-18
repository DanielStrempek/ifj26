/*
 * Projekt: Prekladac IFJ26
 * Subor:   Ast.h
 * Autor:   xsladed00 David Sládek
*/
#ifndef AST_H
#define AST_H

#include <stdio.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

//Druh uzla
typedef enum 
{
    //struktura programu
    AST_PROGRAM,
    AST_FUNC,           //fun add(...)
    AST_PARAM,          //a:int
    AST_BLOCK,          // EOL INDENT <stats> DEDENT 

    //prikazy
    AST_VAR_DECL,       //val/var
    AST_ASSIGN,         
    AST_RETURN, 
    AST_EXPR_STMT,      // volanie na mieste prikazu
    AST_WHILE,
    AST_FOR,
    AST_IF,

    //vyrazy a volania
    AST_CALL,           //add(2,3)
    AST_BINARY,         //5 + 3
    AST_UNARY,          //-5, !true
    AST_LITERAL,        //5, 3.14, "RDY"
    AST_IDENTIFIER      //x, a, b
} AstKind; 

//Datovy typ hodnoty alebo vysledku
typedef enum
{
    AST_TYPE_NONE = 0 ,         //Typ kt zatial nie je urceny
    AST_TYPE_INT,
    AST_TYPE_DOUBLE,
    AST_TYPE_STRING,
    AST_TYPE_UNIT,    
    AST_TYPE_BOOL
} AstType;


//Operacie kt uzol vykonava
typedef enum 
{
    OP_ADD, OP_SUB, OP_MUL, OP_DIV,       // + - * /
    OP_LT, OP_LE, OP_GT, OP_GE,           // < <= > >=
    OP_EQ, OP_NE,                         // == !=
    OP_AND, OP_OR,                        // && ||
    OP_NEG, OP_NOT                        // unarne - a !
} AstOp;

typedef struct AstNode AstNode;

//Ukazovatele na uzly
typedef struct 
{
    AstNode **items;
    size_t count;           //Pocet prvkov
    size_t capacity;
} AstNodeList;

//Jeden uzol
struct AstNode
{
    AstKind kind;
    size_t line;
    size_t column;
    AstType inferred_type;  //typ vyrazu kt urci SA

    union
    {
        struct
        {
            AstNodeList functions;          //lubovolny pocet funkcii, AST_FUNC
        } program;
        
        struct
        {
            char *name;
            bool is_main;           //ma anotaciu @main
            AstNodeList params;     //zoznam parametrov funkcie
            AstType return_type;    //moze byt aj AST_TYPE_NONE
            AstNode *body;          // ukazovatel na jeden uzol, typicky AST_BLOCK
        } function;

        //jeden parameter funkcie
        struct
        {
            char *name;
            AstType type;
        }param;

        //blok prikazov
        struct
        {
            AstNodeList statements;
        } block;

        //Vytvaras novu premennu
        struct
        {
            char *name;
            bool is_mutable;            //true=var   false=val
            AstType declared_type;      //Aj AST_TYPE_NONE
            AstNode *initializer;       //inicializacna hodnota vyraz, volanie ale aj if
        } var_decl;

        //Priradujes novu hodnotu
        struct
        {
            char *name;
            AstNode *value;         //inicializacna hodnota vyraz, volanie ale aj if
        } assign;

        //Uchovava volitelny navratovy vyraz
        struct
        {
            AstNode *value;     //Null ked za return nie je nic
        }return_stmt;

        //Umoznuje volanie funkcie ako samostatny prikaz
        struct
        {
            AstNode *expression;
        } expr_stmt;

        //Uchovavam podmienku a vetvy a aj rozlisujem ci funguje ako prikaz/vyraz
        struct
        {
            AstNode *condition;         //predstavuje podmienku napr x > 10
            AstNode *then_branch;       //vetva pri splnenej podmienke AST_BLOCK, AST_IF, alebo jeden prikaz alebo vyraz
            AstNode *else_branch;       //alternativna vetva, to iste, NULL = bez else
            bool is_expression;         //2 sposoby vyuzitia if prikaz/vyraz
        } if_node;

        struct
        {
            AstNode *condition;     //podmienka napr x < 5
            AstNode *body;          //AST_BLOCK   napr x = x + 1
        } while_stmt;

        struct
        {
            char *iterator_name;        //nazov iteratora napr i
            AstNode *from;              //zaciatok intervalu napr 1 ale aj literal napr. start
            AstNode *to;                //koniec intervalu -||-
            AstNode *step;              //skoky napr po 2    NULL implicitny krok
            bool inclusive_end;         //ci jekoncova hodnota zahrnuta   true = to   false = until
            AstNodeList guards;         //vyrazy za if
            AstNode *body;              // AST_BLOCK alebo jeden prikaz
        }for_stmt;

        //napr 5 + 3 kludne aj vnorene
        struct
        {
            AstOp op;
            AstNode *left;
            AstNode *right;
        }binary;

        //napr. -5
        struct
        {
            AstOp op;
            AstNode *operand;
        }unary;

        struct 
        {
            AstType type;
            union
            {
                int64_t int_value;
                double double_value;
                bool bool_value;
                char *string_value;
            }value;
        } literal;

        struct
        {
            char *name;
        } identifier;

        //napr. print("nieco") alebo add(5,3)
        struct
        {
            char *callee;
            AstNodeList args;
        } call;
    }as;
};

//ostatne polia vynulovane, parser ich nasledne doplni
AstNode *ast_new(AstKind kind, size_t line, size_t column);

//Konstruktory
AstNode *ast_new_binary(AstOp op, AstNode *left, AstNode *right, size_t line, size_t column);
AstNode *ast_new_unary(AstOp op, AstNode *operand, size_t line, size_t column);
AstNode *ast_new_identifier(char *name, size_t line, size_t column);
AstNode *ast_new_int (int64_t value, size_t line, size_t column);
AstNode *ast_new_double(double value, size_t line, size_t column);
AstNode *ast_new_string (char *value, size_t line, size_t column);
AstNode *ast_new_bool(bool value, size_t line, size_t column);
AstNode *ast_new_unit(size_t line, size_t column);

//kopia retazca v dynamickej pamati
char *ast_copy_string(const char *source);

//pridava AST uzol na koniec dynamickeho zoznamu
bool ast_node_list_push(AstNodeList *list, AstNode *node);

//uvlni uzol, vsetky jeho potomky, dynamicke zoznamy, retazce ktore vlastni AST
void ast_free(AstNode *node);

//vypis stromu na kontrolu struktury AST 
void ast_print(const AstNode *node, FILE *out);

#endif