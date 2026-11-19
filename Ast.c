/*
 * Projekt: Prekladac IFJ26
 * Subor:   Ast.c
 * Autor:   xsladed00 David Sládek
*/
#include "Ast.h"

#include <inttypes.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#define AST_LIST_INITIAL_CAPACITY 4

//Vytvori novy AST uzol v pamati, da zakladne informacie a vrati ukazovatel nan
AstNode *ast_new(AstKind kind, size_t line, size_t column)
{
    //Alkokacia cistej pamate, 1. argument'1' chces miesto na jeden uzol   2. kolko bajtov zabera jeden AstNode 
    AstNode *node = calloc(1, sizeof(*node));

    if (node == NULL)           //kontrola alokacie aby sme nemali neplatne adresy
    {
        return NULL;            //chyba 99
    }

    //nastavenie zakl inf
    node->kind = kind;                          // druh Ast uzla
    node->line = line;                          //riadok v zdrojovom kode
    node->column = column;                      //uklada stlpec
    node->inferred_type = AST_TYPE_NONE;        //typ vyrazu este nie je urceny
    return node;
}

//vyt nezavyslej kopie textoveho retazca
char *ast_copy_string (const char *source)      //prijima ukazovatel na text a vracia jeho novu kopiu
{
    if (source == NULL)
    {
        return NULL;
    }

    size_t size = strlen(source) + 1;       //+ 1 --> aj ukoncovaci znak
    char *copy = malloc(size);

    if (copy != NULL) 
    {
        memcpy(copy, source, size);         // kopiruje presne size
    }
    return copy;
}

//vytvaranie binarnych operacii
AstNode *ast_new_binary(AstOp op, AstNode *left, AstNode *right, size_t line, size_t column)
{
    AstNode *node = ast_new(AST_BINARY, line, column);      //vyt uzla

    if (node == NULL)
    {
        return NULL;         //neuvolni left ani right, zostali pri neuspechu vo vlastnictve volajuceho
    }

    node->as.binary.op = op;
    node->as.binary.left = left;
    node->as.binary.right = right;
    return node;
}

//unarna operacia
AstNode *ast_new_unary(AstOp op, AstNode *operand, size_t line, size_t column)
{
    AstNode *node = ast_new(AST_UNARY, line, column);
    if (node == NULL)
    {
        return NULL;
    }

    node->as.unary.op = op;
    node->as.unary.operand = operand;
    return node;
}

//Identifikator si uchova vlastnu kopiu mena
AstNode *ast_new_identifier(char *name, size_t line, size_t column)
{
    if (name == NULL)       //bez mena nema zmysel
    {
        return NULL;
    }

    AstNode *node = ast_new(AST_IDENTIFIER, line, column);
    if (node == NULL)
    {
        return NULL;
    }

    node->as.identifier.name = ast_copy_string(name);

    if (node->as.identifier.name == NULL)
    {
        free(node);     //ak zlyhal mozem uvolnit aby nevzniikol memory leak
        return NULL;
    }
    return node;
}

//zaklad konstruktov pre vsetky typy literalov
static AstNode *new_literal(AstType type, size_t line, size_t column)
{
    AstNode *node = ast_new(AST_LITERAL, line, column);
    if (node == NULL) 
    {
        return NULL;
    }

    node->as.literal.type = type;     //vlastny dat typ znamy uz pri vytvoreni
    node->inferred_type = type;       //vysledny typ pre SA
    return node;
}

//cele cisla
AstNode *ast_new_int(int64_t value, size_t line, size_t column)
{
    AstNode *node = new_literal(AST_TYPE_INT, line, column);
    
    if (node != NULL)       //ulozenie hodnoty
    {
        node->as.literal.value.int_value = value;
    }
    return node;
}

AstNode *ast_new_double(double value, size_t line, size_t column)
{
    AstNode *node = new_literal(AST_TYPE_DOUBLE, line, column);
    
    if (node != NULL) 
    {
        node->as.literal.value.double_value = value;
    }
    return node;
}

//Retazcovy lit kt vlastni kopiu svojej hodnoty
AstNode *ast_new_string(char *value, size_t line, size_t column)
{
    if (value == NULL)
    {
        return NULL;
    }

    char *copy = ast_copy_string(value);
    
    if (copy == NULL)
    {
        return NULL;
    }

    AstNode *node = new_literal(AST_TYPE_STRING, line, column);
    
    if (node == NULL)
    {
        free(copy);         //Kopia nebude potrebna
        return NULL;
    }

    node->as.literal.value.string_value = copy;
    return node;
}

AstNode *ast_new_bool(bool value, size_t line, size_t column)
{
    AstNode *node = new_literal(AST_TYPE_BOOL, line, column);
    
    if (node != NULL) 
    {
        node->as.literal.value.bool_value = value;
    }
    return node;
}

// literal () 
AstNode *ast_new_unit(size_t line, size_t column)
{
    return new_literal(AST_TYPE_UNIT, line, column);
}


//Prida uzol do dynamickeho zoznamu
bool ast_node_list_push(AstNodeList *list, AstNode *node)
{
    if (list == NULL || node == NULL)
    {
        return false;
    }

    if (list->count == list->capacity)      //potrebuejeme viac pamate
    {
        size_t max_items = SIZE_MAX / sizeof(*list->items);     //ochrana pred pretecenim
        
        if (list->capacity > max_items / 2)
        {
            return false;       //zdojnasobenie preskocilo limit
        }

        //Zvacsujeme dvojnasobne, aby sme nerealokovali pri kazdom prvku
        size_t new_capacity = list->capacity == 0 ? AST_LIST_INITIAL_CAPACITY : list->capacity * 2;

        AstNode **new_items = realloc(list->items, new_capacity * sizeof(*list->items));

        if (new_items == NULL) 
        {
            return false;
        }

        list->items = new_items;
        list->capacity = new_capacity;
    }

    list->items[list->count++] = node;
    return true;
}

//Uvolny uzly zoznamu aj jeho pole ukazovatelov
static void list_free(AstNodeList *list)
{
    for (size_t i = 0; i < list->count; i++)
    {
        ast_free(list->items[i]); 
    }

    free (list->items);
    list->items = NULL;
    list->count = 0;
    list->capacity = 0;
}

//Rekurzivne uvolni uzol aj jeho vlastnene casti
void ast_free(AstNode *node)
{
    if (node == NULL) 
    {
        return;
    }

    //Kazdy druh ma ine polia preto ich uvolnujeme poda kind
    switch (node->kind) 
    {
        case AST_PROGRAM:
            list_free(&node->as.program.functions);
            break;

        case AST_FUNC:
            free(node->as.function.name);
            list_free(&node->as.function.params);
            ast_free (node->as.function.body);
            break;

        case AST_PARAM:
            free(node->as.param.name);
            break;

        case AST_BLOCK:
            list_free(&node->as.block.statements);
            break;

        case AST_VAR_DECL:
            free(node->as.var_decl.name);
            ast_free(node->as.var_decl.initializer);
            break;

        case AST_ASSIGN:
            free(node->as.assign.name);
            ast_free (node->as.assign.value);
            break;

        case AST_RETURN:
            ast_free(node->as.return_stmt.value);
            break;

        case AST_EXPR_STMT:
            ast_free(node->as.expr_stmt.expression);
            break;

        case AST_WHILE:
            ast_free (node->as.while_stmt.condition);
            ast_free (node->as.while_stmt.body);
            break;

        case AST_FOR:
            free(node->as.for_stmt.iterator_name);
            ast_free(node->as.for_stmt.from);
            ast_free(node->as.for_stmt.to);
            ast_free (node->as.for_stmt.step);
            list_free(&node->as.for_stmt.guards);
            ast_free(node->as.for_stmt.body);
            break;

        case AST_IF:
            ast_free(node->as.if_node.condition);
            ast_free(node->as.if_node.then_branch);
            ast_free(node->as.if_node.else_branch);
            break;

        case AST_CALL:
            free(node->as.call.callee);
            list_free(&node->as.call.args);
            break;

        case AST_BINARY:
            ast_free (node->as.binary.left);
            ast_free(node->as.binary.right);
            break;

        case AST_UNARY:
            ast_free(node->as.unary.operand);
            break;

        case AST_LITERAL:

            if (node->as.literal.type == AST_TYPE_STRING) {
                free(node->as.literal.value.string_value);
            }
            break;

        case AST_IDENTIFIER:
            free(node->as.identifier.name); 
            break;
    }
    free(node);
}

//textova podoba pre vypis
static const char *type_name(AstType type)
{
    switch (type)
    {
        case AST_TYPE_NONE:   return "?"; 
        case AST_TYPE_INT:    return "Int";
        case AST_TYPE_DOUBLE: return "Double";
        case AST_TYPE_STRING: return "String";
        case AST_TYPE_UNIT:   return "Unit";
        case AST_TYPE_BOOL:   return "Boolean";
    }
    return "<neznamy typ>";
}

//Textova podoba pre vypis
static const char *op_name (AstOp op)
{
    switch (op)
    {
        case OP_ADD: return "+";
        case OP_SUB: return "-";
        case OP_MUL: return "*";
        case OP_DIV: return "/";
        case OP_LT:  return "<";
        case OP_LE:  return "<=";
        case OP_GT:  return ">";
        case OP_GE:  return ">=";
        case OP_EQ:  return "==";
        case OP_NE:  return "!=";
        case OP_AND: return "&&";
        case OP_OR:  return "||";
        case OP_NEG: return "-";
        case OP_NOT: return "!";
    }
    return "<neznamy operator>";
}

static const char *name_or_null(const char *name)
{
    return name != NULL ? name : "<NULL>";
}

//odsadenie zodpoveda hlbke uzla v strome
static void print_indent (FILE *out, size_t depth)
{
    for (size_t i = 0; i < depth; i++) 
    {
        fputs("  ", out);
    }
}

//vypis retazca s escapovanim spec znakov
static void print_string(FILE *out, const char *text)
{
    if (text == NULL) {
        fputs("<NULL>", out);
        return;
    }

    fputc('"', out);
    for (const unsigned char *c = (const unsigned char *)text; *c != '\0'; c++)
    {
        switch (*c)
        {
            case '\n': fputs("\\n", out); break;
            case '\t': fputs("\\t", out); break;
            case '\r': fputs("\\r", out); break;
            case '"':  fputs("\\\"", out); break;
            case '\\': fputs("\\\\", out); break;
            default:
                if (*c < 32 || *c == 127)
                {
                    fprintf(out, "\\x%02X", (unsigned)*c);
                }
                else
                {
                    fputc(*c, out);
                }
                break;
        }
    }
    fputc('"', out);
}

static void print_node (const AstNode *node, FILE *out, size_t depth);

//vypis oznacenia a aj podtrom daneho potomka
static void print_child(const char *label, const AstNode *child, FILE *out, size_t depth)
{
    print_indent(out, depth);
    fprintf(out, "%s:\n", label);
    print_node(child, out, depth + 1);
}

//Volitelneho potomka vypise len ked exstuje
static void print_optional(const char *label, const AstNode *child, FILE *out, size_t depth)
{
    if (child != NULL)
    {
        print_child(label, child, out, depth);
    }
}

static void print_list(const AstNodeList *list, FILE *out, size_t depth)
{
    for (size_t i = 0; i < list->count; i++)
    {
        print_node(list->items[i], out, depth);
    }
}

//vypise nazov zoznamu, pocet prvkov, jednotlive uzly
static void print_named_list(const char *label, const AstNodeList *list, FILE *out, size_t depth)
{
    if (list->count == 0)
    {
        return;
    }

    print_indent (out, depth); 
    fprintf(out, "%s (%zu):\n", label, list->count);
    print_list(list, out, depth + 1);
}

//Vypis nazvu uzla a jeho zakl udaje
static void print_header(const AstNode *node, FILE *out)
{
    switch (node->kind)
    {
        case AST_PROGRAM:
            fputs("Program", out);
            break;

        case AST_FUNC:
            fprintf(out, "Func %s%s : %s",
                    name_or_null(node->as.function.name),
                    node->as.function.is_main ? " @main" : "",
                    type_name (node->as.function.return_type));
            break;

        case AST_PARAM:
            fprintf(out, "Param %s : %s",
                    name_or_null(node->as.param.name),
                    type_name(node->as.param.type));
            break;

        case AST_BLOCK:
            fputs("Block", out);
            break;

        case AST_VAR_DECL:
            fprintf(out, "%s %s : %s",
                    node->as.var_decl.is_mutable ? "Var" : "Val",
                    name_or_null(node->as.var_decl.name),
                    type_name(node->as.var_decl.declared_type));
            break;

        case AST_ASSIGN:
            fprintf (out, "Assign %s", name_or_null(node->as.assign.name));
            break;

        case AST_RETURN:
            fputs("Return", out);
            break;

        case AST_EXPR_STMT: 
            fputs("ExprStmt", out);
            break;

        case AST_WHILE:
            fputs("While", out);
            break;

        case AST_FOR:
            fprintf(out, "For %s (%s)",
                    name_or_null(node->as.for_stmt.iterator_name),
                    node->as.for_stmt.inclusive_end ? "to" : "until");
            break;

        case AST_IF: 
            fprintf(out, "If (%s)", node->as.if_node.is_expression ? "vyraz" : "prikaz");
            break;

        case AST_CALL:
            fprintf(out, "Call %s", name_or_null(node->as.call.callee));
            break;

        case AST_BINARY:
            fprintf(out, "Binary %s", op_name(node->as.binary.op));
            break;

        case AST_UNARY:
            fprintf(out, "Unary %s", op_name(node->as.unary.op));
            break;

        case AST_LITERAL:
            fputs("Literal ", out);
            switch (node->as.literal.type)
            {
                case AST_TYPE_INT:
                    fprintf(out, "%" PRId64, node->as.literal.value.int_value);
                    break;
                case AST_TYPE_DOUBLE:
                    fprintf (out, "%.17g", node->as.literal.value.double_value);
                    break;
                case AST_TYPE_BOOL:
                    fputs(node->as.literal.value.bool_value ? "true" : "false", out);
                    break;
                case AST_TYPE_STRING:
                    print_string(out, node->as.literal.value.string_value);
                    break;
                case AST_TYPE_UNIT:
                    fputs("()", out);
                    break;
                case AST_TYPE_NONE:
                    fputs("<typ literalu nenastaveny>", out);
                    break;
            }
            break;

        case AST_IDENTIFIER:
            fprintf(out, "Identifier %s", name_or_null(node->as.identifier.name));
            break;

        default:
            fprintf(out, "<neznamy uzol %d>", (int)node->kind);
            break;
    }
}

//Rekurzivny vypis AST vratane potomkov
static void print_node(const AstNode *node, FILE *out, size_t depth)
{
    print_indent (out, depth);

    if (node == NULL)
    {
        fputs("<NULL>\n", out);
        return;
    }

    print_header(node, out);
    fprintf(out, "  [%zu:%zu]", node->line, node->column);
    if (node->inferred_type != AST_TYPE_NONE)
    {
        fprintf(out, " -> %s", type_name(node->inferred_type));
    }
    fputc ('\n', out);

    const size_t child = depth + 1;
    switch (node->kind)
    {
        case AST_PROGRAM: 
            print_list(&node->as.program.functions, out, child);
            break;

        case AST_FUNC:
            print_named_list("params", &node->as.function.params, out, child);
            print_child("body", node->as.function.body, out, child);
            break;

        case AST_BLOCK: 
            print_list(&node->as.block.statements, out, child);
            break;

        case AST_VAR_DECL:
            print_node(node->as.var_decl.initializer, out, child);
            break;

        case AST_ASSIGN:
            print_node(node->as.assign.value, out, child);
            break;

        case AST_RETURN:
            if(node->as.return_stmt.value != NULL)
            {
                print_node (node->as.return_stmt.value, out, child);
            }
            break;

        case AST_EXPR_STMT:
            print_node(node->as.expr_stmt.expression, out, child);
            break;

        case AST_WHILE:
            print_child("cond", node->as.while_stmt.condition, out, child);
            print_child("body", node->as.while_stmt.body, out, child);
            break;

        case AST_FOR:
            print_child("from", node->as.for_stmt.from, out, child);
            print_child ("to", node->as.for_stmt.to, out, child);
            print_optional("step", node->as.for_stmt.step, out, child);
            print_named_list("guards", &node->as.for_stmt.guards, out, child);
            print_child ("body", node->as.for_stmt.body, out, child);
            break;

        case AST_IF:
            print_child("cond", node->as.if_node.condition, out, child);
            print_child("then", node->as.if_node.then_branch, out, child);
            if (node->as.if_node.is_expression)
            {
                print_child("else", node->as.if_node.else_branch, out, child);
            }
            else
            {
                print_optional ("else", node->as.if_node.else_branch, out, child);
            }
            break;

        case AST_CALL: 
            print_list(&node->as.call.args, out, child);
            break;

        case AST_BINARY: 
            print_node(node->as.binary.left, out, child);
            print_node(node->as.binary.right, out, child);
            break;

        case AST_UNARY:
            print_node(node->as.unary.operand, out, child);
            break;

        case AST_PARAM:
        case AST_LITERAL:
        case AST_IDENTIFIER:
            break; 
    }
}

//Verejna funkcia na vypis celeho stromu
void ast_print (const AstNode *node, FILE *out)
{
    if(out == NULL)
    {
        return;
    }
    print_node (node, out, 0); 
}


