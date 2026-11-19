// Projekt: prekladac IFJ26
// Subor: expr.c
// Autor: Daniel Strempek (xstremd00)

// precedencna analyza vyrazov expr_parse a typova kontrola vyrazov expr_get_type
//
// tabulka pre dvojicu najvyssi terminal na zasobniku a vstup
//   <  oznaci zaciatok pravidla a vstup polozi na zasobnik
//   =  vstup polozi na zasobnik
//   >  oznacenu cast zasobnika nahradi neterminalom E
//   prazdne policko je syntakticka chyba
//
// pravidla
//   E -> i            literal alebo premenna
//   E -> ( )          literal Unit
//   E -> ( E )
//   E -> E op E       op je * / + - < <= > >= == != && ||
//   E -> - E          unarne minus
//   E -> ! E          negacia

#include "parser.h"
#include "semantic.h"

#include <stdio.h>
#include <stdlib.h>

// symboly precedencnej tabulky v poradi riadkov a stlpcov
typedef enum {
    SYM_UNARY, // unarne - a !
    SYM_MUL, // * /
    SYM_ADD, // + -
    SYM_REL, // < <= > >=
    SYM_EQ, // == !=
    SYM_AND, // &&
    SYM_OR, // ||
    SYM_LPAREN, // (
    SYM_RPAREN, // )
    SYM_OPERAND, // i literal alebo premenna
    SYM_END, // $ dno zasobnika a koniec vyrazu
    SYM_COUNT // pocet symbolov
} Symbol;

// precedencna tabulka riadok je najvyssi terminal na zasobniku stlpec je vstup
// relacne operatory a == != sa nedaju retazit
static const char precedence[SYM_COUNT][SYM_COUNT + 1] = {
    //           u*+r=&|()i$
    /* u  */ "<>>>>>><><>",
    /* *  */ "<>>>>>><><>",
    /* +  */ "<<>>>>><><>",
    /* r  */ "<<< >>><><>",
    /* =  */ "<<<< >><><>",
    /* &  */ "<<<<<>><><>",
    /* |  */ "<<<<<<><><>",
    /* (  */ "<<<<<<<<=< ",
    /* )  */ " >>>>>> > >",
    /* i  */ " >>>>>> > >",
    /* $  */ "<<<<<<<< < ",
};

// polozka zasobnika
typedef struct {
    bool is_terminal;
    Symbol symbol; // iba pre terminal
    bool handle; // tu zacina prava strana pravidla
    AstOp op; // operator pre terminaly operatorov
    size_t line;
    AstNode* node; // uzol pre operand a E
} Item;

// zasobnik poloziek pri zaplneni sa zvacsi
typedef struct {
    Item* items;
    size_t count;
    size_t capacity;
} ItemStack;

// vypise chybu alokacie pamate
static ParserResult no_memory(void)
{
    fputs("Interna chyba prekladaca: nedostatok pamate\n", stderr);
    return PARSER_ERROR_INTERNAL;
}

// uvolni zasobnik aj uzly ktore na nom ostali
static void items_free(ItemStack* stack)
{
    for (size_t i = 0; i < stack->count; i++) {
        ast_free(stack->items[i].node);
    }
    free(stack->items);
    stack->items = NULL;
    stack->count = 0;
    stack->capacity = 0;
}

// vlozi polozku na vrch zasobnika vrati false pri chybe alokacie
static bool items_push(ItemStack* stack, Item item)
{
    if (stack->count == stack->capacity) {
        size_t capacity = stack->capacity == 0 ? 16 : stack->capacity * 2;
        Item* items = realloc(stack->items, capacity * sizeof(Item));
        if (items == NULL) {
            return false;
        }
        stack->items = items;
        stack->capacity = capacity;
    }
    stack->items[stack->count++] = item;
    return true;
}

// vrati index najvyssieho terminalu na dne je vzdy $
static size_t top_terminal(const ItemStack* stack)
{
    size_t i = stack->count - 1;
    while (!stack->items[i].is_terminal) {
        i--;
    }
    return i;
}

// zisti symbol tabulky pre aktualny token
// after_operand predchadzal operand alebo ) podla toho je minus unarne alebo binarne
// depth pocet otvorenych zatvoriek ) navyse uz do vyrazu nepatri
static Symbol classify(TokenType type, bool after_operand, int depth, AstOp* op)
{
    switch (type) {
    case TOKEN_NOT:
        *op = OP_NOT;
        return after_operand ? SYM_END : SYM_UNARY;
    case TOKEN_MINUS:
        *op = after_operand ? OP_SUB : OP_NEG;
        return after_operand ? SYM_ADD : SYM_UNARY;
    case TOKEN_PLUS:
        *op = OP_ADD;
        return SYM_ADD;
    case TOKEN_MUL:
        *op = OP_MUL;
        return SYM_MUL;
    case TOKEN_DIV:
        *op = OP_DIV;
        return SYM_MUL;
    case TOKEN_LESS:
        *op = OP_LT;
        return SYM_REL;
    case TOKEN_LESS_EQUAL:
        *op = OP_LE;
        return SYM_REL;
    case TOKEN_GREATER:
        *op = OP_GT;
        return SYM_REL;
    case TOKEN_GREATER_EQUAL:
        *op = OP_GE;
        return SYM_REL;
    case TOKEN_EQUAL:
        *op = OP_EQ;
        return SYM_EQ;
    case TOKEN_NOT_EQUAL:
        *op = OP_NE;
        return SYM_EQ;
    case TOKEN_AND:
        *op = OP_AND;
        return SYM_AND;
    case TOKEN_OR:
        *op = OP_OR;
        return SYM_OR;
    case TOKEN_LPAREN:
        return after_operand ? SYM_END : SYM_LPAREN;
    case TOKEN_RPAREN:
        return depth > 0 ? SYM_RPAREN : SYM_END;
    case TOKEN_INT:
    case TOKEN_FLOAT:
    case TOKEN_STRING:
    case TOKEN_KW_TRUE:
    case TOKEN_KW_FALSE:
    case TOKEN_IDENTIFIER:
        return after_operand ? SYM_END : SYM_OPERAND;
    default:
        return SYM_END;
    }
}

// vytvori uzol stromu pre literal alebo premennu z aktualneho tokenu
static AstNode* operand_node(const Parser* p)
{
    size_t line = (size_t)p->token.line;
    switch (p->token.type) {
    case TOKEN_INT:
        return ast_new_int((int64_t)p->token.int_value, line, 0);
    case TOKEN_FLOAT:
        return ast_new_double(p->token.float_value, line, 0);
    case TOKEN_STRING:
        return ast_new_string(p->token.text, line, 0);
    case TOKEN_KW_TRUE:
        return ast_new_bool(true, line, 0);
    case TOKEN_KW_FALSE:
        return ast_new_bool(false, line, 0);
    default:
        return ast_new_identifier(p->token.text, line, 0);
    }
}

// nahradi oznacenu cast zasobnika neterminalom E
// vrati syntakticku chybu ak to nie je ziadne pravidlo
static ParserResult reduce(const Parser* p, ItemStack* stack)
{
    size_t start = stack->count;
    while (start > 0 && !stack->items[start - 1].handle) {
        start--;
    }
    if (start == 0) {
        return parser_error(p, "chybny vyraz");
    }
    start--;

    Item* rhs = &stack->items[start];
    size_t length = stack->count - start;
    AstNode* node = NULL;

    if (length == 1 && rhs[0].is_terminal && rhs[0].symbol == SYM_OPERAND) {
        // E -> i
        node = rhs[0].node;
    } else if (length == 2 && rhs[0].is_terminal && rhs[0].symbol == SYM_LPAREN
        && rhs[1].is_terminal && rhs[1].symbol == SYM_RPAREN) {
        // E -> ( )
        node = ast_new_unit(rhs[0].line, 0);
        if (node == NULL) {
            return no_memory();
        }
    } else if (length == 3 && rhs[0].is_terminal && rhs[0].symbol == SYM_LPAREN
        && !rhs[1].is_terminal && rhs[2].is_terminal && rhs[2].symbol == SYM_RPAREN) {
        // E -> ( E )
        node = rhs[1].node;
    } else if (length == 2 && rhs[0].is_terminal && rhs[0].symbol == SYM_UNARY && !rhs[1].is_terminal) {
        // E -> - E a E -> ! E
        node = ast_new_unary(rhs[0].op, rhs[1].node, rhs[0].line, 0);
        if (node == NULL) {
            return no_memory();
        }
    } else if (length == 3 && !rhs[0].is_terminal && rhs[1].is_terminal && !rhs[2].is_terminal
        && rhs[1].symbol >= SYM_MUL && rhs[1].symbol <= SYM_OR) {
        // E -> E op E
        node = ast_new_binary(rhs[1].op, rhs[0].node, rhs[2].node, rhs[1].line, 0);
        if (node == NULL) {
            return no_memory();
        }
    } else {
        return parser_error(p, "chybny vyraz");
    }

    // uzly patria novemu uzlu polozky sa odoberu bez uvolnenia
    stack->count = start;
    Item result = { false, SYM_END, false, OP_ADD, node->line, node };
    stack->items[stack->count++] = result;
    return PARSER_OK;
}

// precedencna analyza vyrazu
// first == NULL cely vyraz
// first != NULL vyraz pokracuje za uz nacitanym identifikatorom
// first patri tejto funkcii aj pri chybe
ParserResult expr_parse(Parser* p, AstNode* first, AstNode** out)
{
    *out = NULL;

    ItemStack stack = { NULL, 0, 0 };
    Item bottom = { true, SYM_END, false, OP_ADD, 0, NULL };
    if (!items_push(&stack, bottom)) {
        ast_free(first);
        return no_memory();
    }

    bool after_operand = false;
    int depth = 0;
    if (first != NULL) {
        Item item = { false, SYM_END, false, OP_ADD, first->line, first };
        if (!items_push(&stack, item)) {
            ast_free(first);
            items_free(&stack);
            return no_memory();
        }
        after_operand = true;
    }

    for (;;) {
        AstOp op = OP_ADD;
        Symbol input = classify(p->token.type, after_operand, depth, &op);
        size_t top = top_terminal(&stack);
        Symbol top_symbol = stack.items[top].symbol;

        // zasobnik $ E a vstup $ je hotovy vyraz
        if (top_symbol == SYM_END && input == SYM_END) {
            if (stack.count != 2) {
                items_free(&stack);
                return parser_error(p, "ocakavany vyraz");
            }
            *out = stack.items[1].node;
            stack.items[1].node = NULL;
            items_free(&stack);
            return PARSER_OK;
        }

        char relation = precedence[top_symbol][input];

        if (relation == '>') {
            ParserResult rc = reduce(p, &stack);
            if (rc != PARSER_OK) {
                items_free(&stack);
                return rc;
            }
            continue;
        }

        if (relation != '<' && relation != '=') {
            items_free(&stack);
            if (top_symbol == input && (input == SYM_REL || input == SYM_EQ)) {
                return parser_error(p, "relacne operatory sa nedaju retazit");
            }
            return parser_error(p, "chybny vyraz");
        }

        // vstup na zasobnik pri < sa oznaci zaciatok pravidla
        Item item = { true, input, false, op, (size_t)p->token.line, NULL };
        if (relation == '<') {
            if (top + 1 < stack.count) {
                stack.items[top + 1].handle = true;
            } else {
                item.handle = true;
            }
        }
        if (input == SYM_OPERAND) {
            item.node = operand_node(p);
            if (item.node == NULL) {
                items_free(&stack);
                return no_memory();
            }
        }
        if (!items_push(&stack, item)) {
            ast_free(item.node);
            items_free(&stack);
            return no_memory();
        }

        if (input == SYM_LPAREN) {
            depth++;
        } else if (input == SYM_RPAREN) {
            depth--;
        }
        after_operand = input == SYM_OPERAND || input == SYM_RPAREN;

        ParserResult rc = parser_advance(p);
        if (rc != PARSER_OK) {
            items_free(&stack);
            return rc;
        }
    }
}

// typova kontrola vyrazov

// prevedie typ zo stromu na typ z tabulky symbolov
static DataType from_ast_type(AstType type)
{
    switch (type) {
    case AST_TYPE_INT:
        return TYPE_INT;
    case AST_TYPE_DOUBLE:
        return TYPE_DOUBLE;
    case AST_TYPE_STRING:
        return TYPE_STRING;
    case AST_TYPE_UNIT:
        return TYPE_UNIT;
    case AST_TYPE_BOOL:
        return TYPE_BOOLEAN;
    default:
        return TYPE_UNKNOWN;
    }
}

// prevedie typ z tabulky symbolov na typ do stromu
static AstType to_ast_type(DataType type)
{
    switch (type) {
    case TYPE_INT:
        return AST_TYPE_INT;
    case TYPE_DOUBLE:
        return AST_TYPE_DOUBLE;
    case TYPE_STRING:
        return AST_TYPE_STRING;
    case TYPE_UNIT:
        return AST_TYPE_UNIT;
    case TYPE_BOOLEAN:
        return AST_TYPE_BOOL;
    default:
        return AST_TYPE_NONE;
    }
}

// zisti ci je typ cislo
static bool is_number(DataType type)
{
    return type == TYPE_INT || type == TYPE_DOUBLE;
}

// vypise typovu chybu
static int type_error(const AstNode* node, const char* message)
{
    fprintf(stderr, "Semanticka chyba na riadku %zu: %s\n", node->line, message);
    return ERR_TYPE;
}

// zisti typ unarneho vyrazu
// - nemeni typ cisla ! iba pre Boolean
static int unary_type(const AstNode* expr, DataType operand, DataType* type)
{
    if (expr->as.unary.op == OP_NOT) {
        if (operand != TYPE_BOOLEAN) {
            return type_error(expr, "operand operatora ! musi byt typu Boolean");
        }
        *type = TYPE_BOOLEAN;
        return ERR_OK;
    }
    if (!is_number(operand)) {
        return type_error(expr, "unarne minus sa da pouzit iba na cislo");
    }
    *type = operand;
    return ERR_OK;
}

// zisti typ binarneho vyrazu podla operatora a typov operandov
static int binary_type(const AstNode* expr, DataType left, DataType right, DataType* type)
{
    bool numbers = is_number(left) && is_number(right);
    bool strings = left == TYPE_STRING && right == TYPE_STRING;

    switch (expr->as.binary.op) {
    case OP_ADD:
        // + nad dvoma retazcami je spojenie
        if (strings) {
            *type = TYPE_STRING;
            return ERR_OK;
        }
        if (!numbers) {
            return type_error(expr, "operator + je iba nad dvoma cislami alebo dvoma retazcami");
        }
        *type = (left == TYPE_DOUBLE || right == TYPE_DOUBLE) ? TYPE_DOUBLE : TYPE_INT;
        return ERR_OK;
    case OP_SUB:
    case OP_MUL:
    case OP_DIV:
        // Int a Int je Int inak Double
        if (!numbers) {
            return type_error(expr, "aritmeticky operator je iba nad dvoma cislami");
        }
        *type = (left == TYPE_DOUBLE || right == TYPE_DOUBLE) ? TYPE_DOUBLE : TYPE_INT;
        return ERR_OK;
    case OP_LT:
    case OP_LE:
    case OP_GT:
    case OP_GE:
        if (!numbers && !strings) {
            return type_error(expr, "porovnat sa daju iba dve cisla alebo dva retazce");
        }
        *type = TYPE_BOOLEAN;
        return ERR_OK;
    case OP_EQ:
    case OP_NE:
        // rovnaky typ alebo dve cisla
        if (!numbers && left != right) {
            return type_error(expr, "== a != porovnavaju hodnoty rovnakeho typu");
        }
        *type = TYPE_BOOLEAN;
        return ERR_OK;
    case OP_AND:
    case OP_OR:
        if (left != TYPE_BOOLEAN || right != TYPE_BOOLEAN) {
            return type_error(expr, "operandy && a || musia byt typu Boolean");
        }
        *type = TYPE_BOOLEAN;
        return ERR_OK;
    default:
        return ERR_INTERNAL;
    }
}

// zisti typ vyrazu a zapise ho do inferred_type kazdeho uzla
// vrati 0 alebo 3 neznama premenna alebo 6 typova chyba
int expr_get_type(AstNode* expr, SymTable* table, DataType* type)
{
    if (expr == NULL || type == NULL) {
        return ERR_INTERNAL;
    }
    DataType result = TYPE_UNKNOWN;
    int rc = ERR_OK;

    switch (expr->kind) {
    case AST_LITERAL:
        result = from_ast_type(expr->as.literal.type);
        break;

    case AST_IDENTIFIER: {
        const VarInfo* var = symtable_lookup_variable(table, expr->as.identifier.name);
        if (var == NULL) {
            fprintf(stderr, "Semanticka chyba na riadku %zu: neznama premenna %s\n", expr->line, expr->as.identifier.name);
            return ERR_UNDEFINED;
        }
        result = var->type;
        break;
    }

    case AST_UNARY: {
        DataType operand = TYPE_UNKNOWN;
        rc = expr_get_type(expr->as.unary.operand, table, &operand);
        if (rc != ERR_OK) {
            return rc;
        }
        rc = unary_type(expr, operand, &result);
        if (rc != ERR_OK) {
            return rc;
        }
        break;
    }

    case AST_BINARY: {
        DataType left = TYPE_UNKNOWN;
        DataType right = TYPE_UNKNOWN;
        rc = expr_get_type(expr->as.binary.left, table, &left);
        if (rc != ERR_OK) {
            return rc;
        }
        rc = expr_get_type(expr->as.binary.right, table, &right);
        if (rc != ERR_OK) {
            return rc;
        }
        rc = binary_type(expr, left, right, &result);
        if (rc != ERR_OK) {
            return rc;
        }
        break;
    }

    default:
        // volanie funkcie vo vyraze je az rozsirenie FUNEXP
        return ERR_INTERNAL;
    }

    expr->inferred_type = to_ast_type(result);
    *type = result;
    return ERR_OK;
}
