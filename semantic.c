// Projekt: prekladac IFJ26
// Subor: semantic.c
// Autor: Michal Širilla (xsirilm00)

#include "semantic.h"

#include <stddef.h>
#include <stdio.h>

// zoznam kontrol podla zadania jazyka, cislo je navratovy kod
//
// program
//   dve funkcie s rovnakym menom 4
//   ziadna funkcia main 3
//   viac funkcii main 4
//   main ma parameter 5
//   main nevracia Unit 6
//
// prikazy
//   val alebo var: meno uz v tom istom bloku existuje 4
//                  hodnota nesedi s napisanym typom 6
//   pouzitie premennej ktora nie je viditelna 3
//   priradenie: do val alebo do parametra 7
//               hodnota ineho typu 6
//   volanie: neznama funkcia 3
//            zly pocet alebo typ argumentov 5
//   if a while: podmienka nie je typu Boolean 6
//   CONTROL:  if ako hodnota musi mat else a vetvy spolocny typ 6
//             medze a krok cyklu for nie su typu Int 6
//             straz cyklu for nie je typu Boolean 6
//
// vstavane funkcie
//   print(Any): Unit                readLine(): String
//   readInt(): Int                  readDouble(): Double
//   toStr(Any): String              toInt(Double): Int
//   strLength(String): Int          subStr(String, Int, Int): String
//   ord(String, Int): Int           chr(Int): String
//   readBoolean(): Boolean
//
// co kontrola zapise do stromu (inferred_type)
//   volanie funkcie: navratovy typ
//   if: typ hodnoty, AST_TYPE_NONE ak vetvy spolocny typ nemaju
//   val, var a priradenie: typ premennej
//   vyraz: typ ktory vratila expr_get_type

// stav ktory si kontrola nesie so sebou
typedef struct {
    SymTable* table;
    FuncInfo* current_function; // funkcia ktorej telo sa prave kontroluje
} Semantic;

// ako konci blok alebo prikaz
typedef struct {
    bool returns; // na kazdej ceste konci prikazom return
    DataType type; // typ hodnoty posledneho prikazu
} BlockEnd;

// jedna vstavana funkcia
typedef struct {
    const char* name;
    DataType return_type;
    int param_count;
    DataType param_types[3];
} Builtin;

static const Builtin builtins[] = {
    { "print", TYPE_UNIT, 1, { TYPE_ANY } },
    { "readLine", TYPE_STRING, 0, { TYPE_UNKNOWN } },
    { "readInt", TYPE_INT, 0, { TYPE_UNKNOWN } },
    { "readDouble", TYPE_DOUBLE, 0, { TYPE_UNKNOWN } },
    { "toStr", TYPE_STRING, 1, { TYPE_ANY } },
    { "toInt", TYPE_INT, 1, { TYPE_DOUBLE } },
    { "strLength", TYPE_INT, 1, { TYPE_STRING } },
    { "subStr", TYPE_STRING, 3, { TYPE_STRING, TYPE_INT, TYPE_INT } },
    { "ord", TYPE_INT, 2, { TYPE_STRING, TYPE_INT } },
    { "chr", TYPE_STRING, 1, { TYPE_INT } },
    { "readBoolean", TYPE_BOOLEAN, 0, { TYPE_UNKNOWN } },
};

// kontrola tela funkcie a bloku sa volaju navzajom s kontrolou prikazov
static int check_function(Semantic* sem, AstNode* node);
static int check_body(Semantic* sem, AstNode* body, BlockEnd* end);
static int check_if(Semantic* sem, AstNode* node, BlockEnd* end);

// typ zo stromu prevedie na typ tabulky symbolov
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

// typ tabulky symbolov prevedie na typ stromu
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

// spolocny typ dvoch vetiev if, TYPE_UNKNOWN ak ziadny nemaju
static DataType common_type(DataType first, DataType second)
{
    if (first == second) {
        return first;
    }
    if (first == TYPE_INT && second == TYPE_DOUBLE) {
        return TYPE_DOUBLE;
    }
    if (first == TYPE_DOUBLE && second == TYPE_INT) {
        return TYPE_DOUBLE;
    }
    return TYPE_UNKNOWN;
}

// sedi typ actual tam kde sa caka typ expected
// Int sa da pouzit tam kde sa caka Double, na TYPE_ANY sedi vsetko
static bool type_fits(DataType expected, DataType actual)
{
    if (expected == TYPE_ANY) {
        return true;
    }
    if (expected == actual) {
        return true;
    }
    if (expected == TYPE_DOUBLE && actual == TYPE_INT) {
        return true;
    }
    return false;
}

// vypise chybu na stderr a vrati jej kod
static int sem_error(int code, size_t line, const char* message)
{
    fprintf(stderr, "Semanticka chyba na riadku %zu: %s\n", line, message);
    return code;
}

// typ vyrazu zisti cast A, tu sa iba zapise do uzla
static int expression_type(Semantic* sem, AstNode* expr, DataType* type)
{
    int result = expr_get_type(expr, sem->table, type);
    if (result != ERR_OK) {
        return result;
    }
    expr->inferred_type = to_ast_type(*type);
    return ERR_OK;
}

// krok 1 vlozi do tabulky symbolov vsetky vstavane funkcie
static int register_builtins(Semantic* sem)
{
    static const char* param_names[] = { "p1", "p2", "p3" };
    int count = sizeof(builtins) / sizeof(builtins[0]);

    for (int i = 0; i < count; i++) {
        FuncInfo* function = NULL;
        int result = symtable_define_function(sem->table, builtins[i].name, &function);
        if (result != ERR_OK) {
            return result;
        }
        function->return_type = builtins[i].return_type;
        function->has_explicit_return_type = true;
        function->is_builtin = true;
        function->state = FUNC_CHECKED;

        for (int p = 0; p < builtins[i].param_count; p++) {
            result = symtable_function_add_param(function, param_names[p], builtins[i].param_types[p]);
            if (result != ERR_OK) {
                return result;
            }
        }
    }
    return ERR_OK;
}

// krok 2 vlozi do tabulky symbolov hlavicky vsetkych funkcii programu a do tiel sa nepozera
static int collect_functions(Semantic* sem, AstNode* program)
{
    const AstNodeList* functions = &program->as.program.functions;

    for (size_t i = 0; i < functions->count; i++) {
        AstNode* node = functions->items[i];
        FuncInfo* function = NULL;
        int result = symtable_define_function(sem->table, node->as.function.name, &function);
        if (result == ERR_REDEFINITION) {
            return sem_error(ERR_REDEFINITION, node->line, "funkcia s tymto menom uz existuje");
        }
        if (result != ERR_OK) {
            return result;
        }

        const AstNodeList* params = &node->as.function.params;
        for (size_t p = 0; p < params->count; p++) {
            const AstNode* param = params->items[p];
            result = symtable_function_add_param(function, param->as.param.name, from_ast_type(param->as.param.type));
            if (result == ERR_REDEFINITION) {
                return sem_error(ERR_REDEFINITION, param->line, "dva parametre s rovnakym menom");
            }
            if (result != ERR_OK) {
                return result;
            }
        }

        // AST_TYPE_NONE znamena ze navratovy typ nie je napisany
        if (node->as.function.return_type != AST_TYPE_NONE) {
            function->return_type = from_ast_type(node->as.function.return_type);
            function->has_explicit_return_type = true;
        }
        function->is_main = node->as.function.is_main;
        function->node = node; // tabulka si pamata kde je funkcia v strome
    }
    return ERR_OK;
}

// krok 3 skontroluje ze existuje prave jedna spravna funkcia main
static int check_main(const AstNode* program)
{
    const AstNodeList* functions = &program->as.program.functions;
    const AstNode* main_node = NULL;

    for (size_t i = 0; i < functions->count; i++) {
        const AstNode* node = functions->items[i];
        if (!node->as.function.is_main) {
            continue;
        }
        if (main_node != NULL) {
            return sem_error(ERR_REDEFINITION, node->line, "druha funkcia @main");
        }
        main_node = node;
    }

    if (main_node == NULL) {
        return sem_error(ERR_UNDEFINED, 0, "chyba funkcia @main");
    }
    if (main_node->as.function.params.count > 0) {
        return sem_error(ERR_CALL, main_node->line, "funkcia @main nesmie mat parametre");
    }
    AstType type = main_node->as.function.return_type;
    if (type != AST_TYPE_NONE && type != AST_TYPE_UNIT) {
        return sem_error(ERR_TYPE, main_node->line, "funkcia @main musi vracat Unit");
    }
    return ERR_OK;
}

// skontroluje volanie funkcie a do type ulozi jej navratovy typ
static int check_call(Semantic* sem, AstNode* call, DataType* type)
{
    FuncInfo* function = symtable_lookup_function(sem->table, call->as.call.callee);
    if (function == NULL) {
        return sem_error(ERR_UNDEFINED, call->line, "neznama funkcia");
    }

    // typ kazdeho argumentu a ich pocet
    const AstNodeList* args = &call->as.call.args;
    size_t param_count = (size_t)function->param_count;
    for (size_t i = 0; i < args->count; i++) {
        DataType arg_type = TYPE_UNKNOWN;
        int result = expression_type(sem, args->items[i], &arg_type);
        if (result != ERR_OK) {
            return result;
        }
        if (i < param_count && !type_fits(function->param_types[i], arg_type)) {
            return sem_error(ERR_CALL, call->line, "zly typ argumentu");
        }
    }
    if (args->count != param_count) {
        return sem_error(ERR_CALL, call->line, "zly pocet argumentov");
    }

    // navratovy typ volanej funkcie este nie je znamy, treba z tela odvodit typ
    if (function->return_type == TYPE_UNKNOWN) {
        if (function->state == FUNC_IN_PROGRESS) {
            return sem_error(ERR_TYPE, call->line, "rekurzia bez napisaneho navratoveho typu");
        }
        int result = check_function(sem, function->node);
        if (result != ERR_OK) {
            return result;
        }
    }

    call->inferred_type = to_ast_type(function->return_type);
    *type = function->return_type;
    return ERR_OK;
}

// typ hodnoty na pravej strane, hodnota je volanie funkcie, if alebo vyraz
static int value_type(Semantic* sem, AstNode* value, DataType* type)
{
    if (value == NULL) {
        return ERR_INTERNAL;
    }
    if (value->kind == AST_CALL) {
        return check_call(sem, value, type);
    }
    // if pouzity ako hodnota musi mat vetvu else a obe vetvy spolocny typ
    if (value->kind == AST_IF) {
        if (value->as.if_node.else_branch == NULL) {
            return sem_error(ERR_TYPE, value->line, "if pouzity ako hodnota musi mat vetvu else");
        }
        BlockEnd end;
        int result = check_if(sem, value, &end);
        if (result != ERR_OK) {
            return result;
        }
        if (end.type == TYPE_UNKNOWN) {
            return sem_error(ERR_TYPE, value->line, "vetvy if nemaju spolocny typ");
        }
        *type = end.type;
        return ERR_OK;
    }
    return expression_type(sem, value, type);
}

// val meno = hodnota alebo var meno = hodnota
static int check_var_def(Semantic* sem, AstNode* node)
{
    // najprv hodnota, premenna v nej este nie je viditelna
    DataType value = TYPE_UNKNOWN;
    int result = value_type(sem, node->as.var_decl.initializer, &value);
    if (result != ERR_OK) {
        return result;
    }

    // typ premennej je napisany typ alebo typ hodnoty
    DataType type = value;
    if (node->as.var_decl.declared_type != AST_TYPE_NONE) {
        type = from_ast_type(node->as.var_decl.declared_type);
        if (!type_fits(type, value)) {
            return sem_error(ERR_TYPE, node->line, "hodnota nesedi s typom premennej");
        }
    }

    result = symtable_define_variable(sem->table, node->as.var_decl.name, type, node->as.var_decl.is_mutable, NULL);
    if (result == ERR_REDEFINITION) {
        return sem_error(ERR_REDEFINITION, node->line, "premenna v tomto bloku uz existuje");
    }
    if (result != ERR_OK) {
        return result;
    }

    node->inferred_type = to_ast_type(type);
    return ERR_OK;
}

// meno = hodnota
static int check_assign(Semantic* sem, AstNode* node)
{
    const VarInfo* var = symtable_lookup_variable(sem->table, node->as.assign.name);
    if (var == NULL) {
        return sem_error(ERR_UNDEFINED, node->line, "neznama premenna");
    }
    if (!var->is_mutable) {
        return sem_error(ERR_IMMUTABLE, node->line, "do val ani do parametra sa neda priradit");
    }

    DataType value = TYPE_UNKNOWN;
    int result = value_type(sem, node->as.assign.value, &value);
    if (result != ERR_OK) {
        return result;
    }
    if (!type_fits(var->type, value)) {
        return sem_error(ERR_TYPE, node->line, "hodnota nesedi s typom premennej");
    }

    node->inferred_type = to_ast_type(var->type);
    return ERR_OK;
}

// podmienka if a while (a straz cyklu for) musi byt typu Boolean
static int check_condition(Semantic* sem, AstNode* condition)
{
    if (condition == NULL) {
        return ERR_INTERNAL;
    }

    DataType type = TYPE_UNKNOWN;
    int result = expression_type(sem, condition, &type);
    if (result != ERR_OK) {
        return result;
    }
    if (type != TYPE_BOOLEAN) {
        return sem_error(ERR_TYPE, condition->line, "podmienka musi byt typu Boolean");
    }
    return ERR_OK;
}

// skontroluje telo (blok alebo jeden prikaz) vo vlastnom rozsahu platnosti
static int check_scoped_body(Semantic* sem, AstNode* body, BlockEnd* end)
{
    int result = symtable_enter_scope(sem->table, false);
    if (result != ERR_OK) {
        return result;
    }
    result = check_body(sem, body, end);
    symtable_leave_scope(sem->table);
    return result;
}

// while podmienka do telo
static int check_while(Semantic* sem, AstNode* node)
{
    int result = check_condition(sem, node->as.while_stmt.condition);
    if (result != ERR_OK) {
        return result;
    }
    BlockEnd ignored;
    return check_scoped_body(sem, node->as.while_stmt.body, &ignored);
}

// for meno <- od to do [by krok] [straze] do telo
static int check_for(Semantic* sem, AstNode* node)
{
    // medze a krok su vyrazy typu Int, riadiaca premenna v nich este nie je viditelna
    // krok je nepovinny
    AstNode* bounds[3] = { node->as.for_stmt.from, node->as.for_stmt.to, node->as.for_stmt.step };
    for (int i = 0; i < 3; i++) {
        if (bounds[i] == NULL) {
            if (i == 2) {
                continue;
            }
            return ERR_INTERNAL;
        }
        DataType type = TYPE_UNKNOWN;
        int result = expression_type(sem, bounds[i], &type);
        if (result != ERR_OK) {
            return result;
        }
        if (type != TYPE_INT) {
            return sem_error(ERR_TYPE, node->line, "medze a krok cyklu for musia byt typu Int");
        }
    }

    // rozsah pre riadiacu premennu, je to nova nemenitelna premenna typu Int
    int result = symtable_enter_scope(sem->table, false);
    if (result != ERR_OK) {
        return result;
    }
    result = symtable_define_variable(sem->table, node->as.for_stmt.iterator_name, TYPE_INT, false, NULL);
    if (result != ERR_OK) {
        return result;
    }

    // straze riadiacu premennu uz vidia
    const AstNodeList* guards = &node->as.for_stmt.guards;
    for (size_t i = 0; i < guards->count; i++) {
        result = check_condition(sem, guards->items[i]);
        if (result != ERR_OK) {
            return result;
        }
    }

    // telo ma vlastny rozsah, moze riadiacu premennu zatienit
    BlockEnd ignored;
    result = check_scoped_body(sem, node->as.for_stmt.body, &ignored);
    if (result != ERR_OK) {
        return result;
    }
    symtable_leave_scope(sem->table);
    return ERR_OK;
}

// if podmienka then vetva else vetva
// chybajuca vetva else sa sprava ako prazdna vetva s hodnotou Unit
static int check_if(Semantic* sem, AstNode* node, BlockEnd* end)
{
    int result = check_condition(sem, node->as.if_node.condition);
    if (result != ERR_OK) {
        return result;
    }

    BlockEnd then_end;
    result = check_scoped_body(sem, node->as.if_node.then_branch, &then_end);
    if (result != ERR_OK) {
        return result;
    }

    BlockEnd else_end;
    result = check_scoped_body(sem, node->as.if_node.else_branch, &else_end);
    if (result != ERR_OK) {
        return result;
    }

    // if konci prikazom return iba ak nim koncia obe vetvy
    end->returns = then_end.returns && else_end.returns;
    // ak spolocny typ nie je, chyba sa hlasi az tam kde sa hodnota pouzije
    if (then_end.returns) {
        end->type = else_end.type;
    } else if (else_end.returns) {
        end->type = then_end.type;
    } else {
        end->type = common_type(then_end.type, else_end.type);
    }

    node->inferred_type = to_ast_type(end->type);
    return ERR_OK;
}

// return hodnota alebo samotny return
static int check_return(Semantic* sem, AstNode* node)
{
    const FuncInfo* function = sem->current_function;

    if (!function->has_explicit_return_type) {
        return sem_error(ERR_TYPE, node->line, "return vo funkcii bez napisaneho navratoveho typu");
    }

    if (node->as.return_stmt.value == NULL) {
        if (function->return_type != TYPE_UNIT) {
            return sem_error(ERR_TYPE, node->line, "samotny return je povoleny iba vo funkcii s typom Unit");
        }
        return ERR_OK;
    }

    DataType value = TYPE_UNKNOWN;
    int result = value_type(sem, node->as.return_stmt.value, &value);
    if (result != ERR_OK) {
        return result;
    }

    // vo funkcii s typom Unit sa hodnota vyhodnoti a zahodi
    if (function->return_type == TYPE_UNIT) {
        return ERR_OK;
    }
    if (!type_fits(function->return_type, value)) {
        return sem_error(ERR_TYPE, node->line, "vratena hodnota nesedi s navratovym typom");
    }
    return ERR_OK;
}

// skontroluje jeden prikaz a do end ulozi ako konci
static int check_statement(Semantic* sem, AstNode* node, BlockEnd* end)
{
    // definicia, priradenie a cykly nemaju hodnotu, vysledok je Unit
    end->returns = false;
    end->type = TYPE_UNIT;

    switch (node->kind) {
    case AST_VAR_DECL:
        return check_var_def(sem, node);
    case AST_ASSIGN:
        return check_assign(sem, node);
    case AST_WHILE:
        return check_while(sem, node);
    case AST_FOR:
        return check_for(sem, node);
    case AST_RETURN:
        end->returns = true;
        end->type = TYPE_UNKNOWN;
        return check_return(sem, node);
    case AST_IF:
        return check_if(sem, node, end);
    case AST_BLOCK:
        return check_scoped_body(sem, node, end);
    case AST_EXPR_STMT:
        // volanie alebo vyraz na mieste prikazu
        return value_type(sem, node->as.expr_stmt.expression, &end->type);
    case AST_CALL:
    case AST_BINARY:
    case AST_UNARY:
    case AST_LITERAL:
    case AST_IDENTIFIER:
        // telo funkcie alebo vetva tvorena jedinou hodnotou
        return value_type(sem, node, &end->type);
    default:
        return ERR_INTERNAL;
    }
}

// skontroluje telo funkcie, vetvu alebo telo cyklu
// telo je blok prikazov, jeden prikaz, jedna hodnota alebo NULL (chybajuca vetva else)
// end hovori ako konci posledny prikaz, prazdne telo ma hodnotu Unit
static int check_body(Semantic* sem, AstNode* body, BlockEnd* end)
{
    end->returns = false;
    end->type = TYPE_UNIT;

    if (body == NULL) {
        return ERR_OK;
    }
    if (body->kind != AST_BLOCK) {
        return check_statement(sem, body, end);
    }

    const AstNodeList* statements = &body->as.block.statements;
    for (size_t i = 0; i < statements->count; i++) {
        int result = check_statement(sem, statements->items[i], end);
        if (result != ERR_OK) {
            return result;
        }
    }
    return ERR_OK;
}

// po kontrole tela porovna jeho koniec s navratovym typom funkcie
// alebo navratovy typ z konca tela odvodi
static int finish_return_type(FuncInfo* function, const AstNode* node, BlockEnd end)
{
    if (function->has_explicit_return_type) {
        // funkcia s typom Unit moze koncit cimkolvek
        if (function->return_type == TYPE_UNIT) {
            return ERR_OK;
        }
        // kazda cesta konci prikazom return, tie uz skontroloval check_return
        if (end.returns) {
            return ERR_OK;
        }
        if (end.type == TYPE_UNKNOWN || !type_fits(function->return_type, end.type)) {
            return sem_error(ERR_TYPE, node->line, "telo funkcie nekonci hodnotou navratoveho typu");
        }
        return ERR_OK;
    }

    // navratovy typ nie je napisany, odvodi sa z posledneho prikazu tela
    if (end.type == TYPE_UNKNOWN) {
        return sem_error(ERR_TYPE, node->line, "navratovy typ sa neda odvodit");
    }
    function->return_type = end.type;

    if (function->is_main && function->return_type != TYPE_UNIT) {
        return sem_error(ERR_TYPE, node->line, "funkcia @main musi vracat Unit");
    }
    return ERR_OK;
}

// skontroluje telo jednej funkcie
// vola sa aj zo stredu inej funkcie ked treba odvodit navratovy typ volanej
static int check_function(Semantic* sem, AstNode* node)
{
    FuncInfo* function = symtable_lookup_function(sem->table, node->as.function.name);
    if (function == NULL) {
        return ERR_INTERNAL;
    }
    FuncInfo* previous = sem->current_function;
    sem->current_function = function;
    function->state = FUNC_IN_PROGRESS;

    // prvy rozsah: parametre
    int result = symtable_enter_scope(sem->table, true);
    if (result != ERR_OK) {
        return result;
    }
    for (int i = 0; i < function->param_count; i++) {
        result = symtable_define_variable(sem->table, function->param_names[i], function->param_types[i], false, NULL);
        if (result != ERR_OK) {
            return result;
        }
    }

    // druhy rozsah: telo
    BlockEnd end;
    result = check_scoped_body(sem, node->as.function.body, &end);
    if (result != ERR_OK) {
        return result;
    }
    symtable_leave_scope(sem->table);

    result = finish_return_type(function, node, end);
    if (result != ERR_OK) {
        return result;
    }

    function->state = FUNC_CHECKED;
    sem->current_function = previous;
    return ERR_OK;
}

// krok 4 prejde telo kazdej funkcie prikaz po prikaze
// funkcie skontrolovane skor preskoci
static int check_function_bodies(Semantic* sem, AstNode* program)
{
    const AstNodeList* functions = &program->as.program.functions;

    for (size_t i = 0; i < functions->count; i++) {
        AstNode* node = functions->items[i];
        const FuncInfo* function = symtable_lookup_function(sem->table, node->as.function.name);
        if (function == NULL) {
            return ERR_INTERNAL;
        }
        if (function->state != FUNC_NOT_CHECKED) {
            continue;
        }
        int result = check_function(sem, node);
        if (result != ERR_OK) {
            return result;
        }
    }
    return ERR_OK;
}

// skontroluje zmysel celeho programu, vrati 0 alebo kod prvej najdenej chyby
int semantic_analyze(AstNode* program, SymTable* table)
{
    if (table == NULL || program == NULL || program->kind != AST_PROGRAM) {
        return ERR_INTERNAL;
    }

    Semantic sem;
    sem.table = table;
    sem.current_function = NULL;

    int result = register_builtins(&sem);
    if (result != ERR_OK) {
        return result;
    }

    result = collect_functions(&sem, program);
    if (result != ERR_OK) {
        return result;
    }

    result = check_main(program);
    if (result != ERR_OK) {
        return result;
    }

    return check_function_bodies(&sem, program);
}
