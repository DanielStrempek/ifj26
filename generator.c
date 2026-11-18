// Projekt: prekladac IFJ26
// Subor: generator.c
// Autor: Adrián Staník (xstania00)

#include <stdio.h>
#include "generator.h"
#include <inttypes.h>
#include <stdlib.h>
#include <string.h>

// Generuje povinnu uvodnu hlavicku
void gen_init(void)
{
    printf(".IFJcode26\n");
    printf("DEFVAR GF@%%t1\n");
    printf("DEFVAR GF@%%t2\n");
    printf("JUMP $$start\n");
    printf("LABEL $$exit40\n");
    printf("EXIT int@40\n");
}

// Generuje vstupny bod programu, ktory vola hlavnu funkciu
void gen_entry(const char* main_name)
{
    printf("LABEL $$start\n");
    printf("CREATEFRAME\n");
    printf("CALL $%s\n", main_name);
    printf("EXIT int@0\n");
}

// Generuje vstavanu funkciu pre nacitanie celeho cisla z stdin
void gen_builtin_readInt(void)
{
    printf("LABEL $readInt\n");
    printf("PUSHFRAME\n");
    printf("DEFVAR LF@%%retval\n");
    printf("READ LF@%%retval int\n");
    printf("JUMPIFNEQ $$readInt_end LF@%%retval nil@nil\n");
    printf("MOVE LF@%%retval int@0\n");
    printf("LABEL $$readInt_end\n");
    printf("POPFRAME\n");
    printf("RETURN\n");
}

// Generuje vstavanu funkciu pre nacitanie desatinneho cisla z stdin
void gen_builtin_readDouble(void)
{
    printf("LABEL $readDouble\n");
    printf("PUSHFRAME\n");
    printf("DEFVAR LF@%%retval\n");
    printf("READ LF@%%retval float\n");
    printf("JUMPIFNEQ $$readDouble_end LF@%%retval nil@nil\n");
    printf("MOVE LF@%%retval float@0x0p+0\n");
    printf("LABEL $$readDouble_end\n");
    printf("POPFRAME\n");
    printf("RETURN\n");
}

// Generuje vstavanu funkciu pre nacitanie textoveho retazca z stdin
void gen_builtin_readLine(void)
{
    printf("LABEL $readLine\n");
    printf("PUSHFRAME\n");
    printf("DEFVAR LF@%%retval\n");
    printf("READ LF@%%retval string\n");
    printf("JUMPIFNEQ $$readLine_end LF@%%retval nil@nil\n");
    printf("MOVE LF@%%retval string@\n");
    printf("LABEL $$readLine_end\n");
    printf("POPFRAME\n");
    printf("RETURN\n");
}

// Generuje vstavanu funkciu pre vypis hodnoty na stdout s osetrenim typu Unit
void gen_builtin_print(void)
{
    printf("LABEL $print\n");
    printf("PUSHFRAME\n");
    printf("DEFVAR LF@%%retval\n");
    printf("MOVE LF@%%retval nil@nil\n");

    printf("DEFVAR LF@%%type\n");
    printf("TYPE LF@%%type LF@%%arg1\n");
    printf("JUMPIFEQ $$print_nil LF@%%type string@nil\n");

    printf("WRITE LF@%%arg1\n");
    printf("JUMP $$print_end\n");

    printf("LABEL $$print_nil\n");
    printf("WRITE string@()\n");

    printf("LABEL $$print_end\n");
    printf("POPFRAME\n");
    printf("RETURN\n");
}

// Generuje vstavanu funkciu pre prevod desatinneho na cele cislo
void gen_builtin_toInt(void)
{
    printf("LABEL $toInt\n");
    printf("PUSHFRAME\n");
    printf("DEFVAR LF@%%retval\n");
    printf("FLOAT2INT LF@%%retval LF@%%arg1\n");
    printf("POPFRAME\n");
    printf("RETURN\n");
}

// Generuje vstavanu funkciu pre zistenie dlzky textoveho retazca
void gen_builtin_strLength(void)
{
    printf("LABEL $strLength\n");
    printf("PUSHFRAME\n");
    printf("DEFVAR LF@%%retval\n");
    printf("STRLEN LF@%%retval LF@%%arg1\n");
    printf("POPFRAME\n");
    printf("RETURN\n");
}

// Generuje vstavanu funkciu pre prevod ORD/ASCII hodnoty na prislusny znak
void gen_builtin_chr(void)
{
    printf("LABEL $chr\n");
    printf("PUSHFRAME\n");
    printf("DEFVAR LF@%%retval\n");
    printf("INT2CHAR LF@%%retval LF@%%arg1\n");
    printf("POPFRAME\n");
    printf("RETURN\n");
}

// Generuje vstavanu funkciu na zistenie ORD/ASCII hodnoty znaku na zadanom indexe
void gen_builtin_ord(void)
{
    printf("LABEL $ord\n");
    printf("PUSHFRAME\n");
    printf("DEFVAR LF@%%retval\n");
    printf("MOVE LF@%%retval int@-1\n");

    printf("DEFVAR LF@%%len\n");
    printf("STRLEN LF@%%len LF@%%arg1\n");

    printf("DEFVAR LF@%%cmp\n");

    printf("LT LF@%%cmp LF@%%arg2 int@0\n");
    printf("JUMPIFEQ $$ord_end LF@%%cmp bool@true\n");

    printf("LT LF@%%cmp LF@%%arg2 LF@%%len\n");
    printf("JUMPIFEQ $$ord_end LF@%%cmp bool@false\n");

    printf("STRI2INT LF@%%retval LF@%%arg1 LF@%%arg2\n");

    printf("LABEL $$ord_end\n");
    printf("POPFRAME\n");
    printf("RETURN\n");
}

// Generuje vstavanu funkciu pre vyber podretazca z textoveho retazca s osetrenim chybovych stavov
void gen_builtin_subStr(void)
{
    printf("LABEL $subStr\n");
    printf("PUSHFRAME\n");
    printf("DEFVAR LF@%%retval\n");
    printf("MOVE LF@%%retval string@\n");

    printf("DEFVAR LF@%%len\n");
    printf("STRLEN LF@%%len LF@%%arg1\n");

    printf("DEFVAR LF@%%cmp\n");

    // start < 0 -> ERROR 40
    printf("LT LF@%%cmp LF@%%arg2 int@0\n");
    printf("JUMPIFEQ $$subStr_err LF@%%cmp bool@true\n");

    // end < 0 -> ERROR 40
    printf("LT LF@%%cmp LF@%%arg3 int@0\n");
    printf("JUMPIFEQ $$subStr_err LF@%%cmp bool@true\n");

    // start > end -> ERROR 40
    printf("GT LF@%%cmp LF@%%arg2 LF@%%arg3\n");
    printf("JUMPIFEQ $$subStr_err LF@%%cmp bool@true\n");

    // start >= len -> ERROR 40
    printf("LT LF@%%cmp LF@%%arg2 LF@%%len\n");
    printf("JUMPIFEQ $$subStr_err LF@%%cmp bool@false\n");

    // end > len -> ERROR 40
    printf("GT LF@%%cmp LF@%%arg3 LF@%%len\n");
    printf("JUMPIFEQ $$subStr_err LF@%%cmp bool@true\n");

    // Samotny cyklus na skopirovanie podretazca
    printf("DEFVAR LF@%%char\n");
    printf("LABEL $$subStr_loop\n");
    printf("JUMPIFEQ $$subStr_end LF@%%arg2 LF@%%arg3\n");

    printf("GETCHAR LF@%%char LF@%%arg1 LF@%%arg2\n");
    printf("CONCAT LF@%%retval LF@%%retval LF@%%char\n");
    printf("ADD LF@%%arg2 LF@%%arg2 int@1\n");
    printf("JUMP $$subStr_loop\n");

    printf("LABEL $$subStr_err\n");
    printf("EXIT int@40\n");

    printf("LABEL $$subStr_end\n");
    printf("POPFRAME\n");
    printf("RETURN\n");
}

// Generuje vstavanu funkciu pre dynamicky prevod roznych datovych typov na string
void gen_builtin_toStr(void)
{
    printf("LABEL $toStr\n");
    printf("PUSHFRAME\n");
    printf("DEFVAR LF@%%retval\n");
    printf("DEFVAR LF@%%type\n");

    printf("TYPE LF@%%type LF@%%arg1\n");

    printf("JUMPIFEQ $$toStr_int LF@%%type string@int\n");
    printf("JUMPIFEQ $$toStr_float LF@%%type string@float\n");
    printf("JUMPIFEQ $$toStr_bool LF@%%type string@bool\n");
    printf("JUMPIFEQ $$toStr_nil LF@%%type string@nil\n");

    printf("MOVE LF@%%retval LF@%%arg1\n");
    printf("JUMP $$toStr_end\n");

    printf("LABEL $$toStr_int\n");
    printf("INT2STR LF@%%retval LF@%%arg1\n");
    printf("JUMP $$toStr_end\n");

    printf("LABEL $$toStr_float\n");
    printf("FLOAT2STR LF@%%retval LF@%%arg1\n");
    printf("JUMP $$toStr_end\n");

    printf("LABEL $$toStr_nil\n");
    printf("MOVE LF@%%retval string@()\n");
    printf("JUMP $$toStr_end\n");

    printf("LABEL $$toStr_bool\n");
    printf("JUMPIFEQ $$toStr_bool_true LF@%%arg1 bool@true\n");
    printf("MOVE LF@%%retval string@false\n");
    printf("JUMP $$toStr_end\n");
    printf("LABEL $$toStr_bool_true\n");
    printf("MOVE LF@%%retval string@true\n");

    printf("LABEL $$toStr_end\n");
    printf("POPFRAME\n");
    printf("RETURN\n");
}

void gen_all_builtins(void)
{
    gen_builtin_readInt();
    gen_builtin_readDouble();
    gen_builtin_readLine();
    gen_builtin_print();
    gen_builtin_toInt();
    gen_builtin_strLength();
    gen_builtin_chr();
    gen_builtin_ord();
    gen_builtin_subStr();
    gen_builtin_toStr();
}

// Zaznam o hlavicke uzivatelskej funkcie
typedef struct {
    const char* name; // nazov funkcie
    AstType ret;      // navratovy typ funkcie
    size_t nparams;   // pocet formalnych parametrov
    AstType* ptypes;  // pole datovych typov jednotlivych parametrov
} FuncSig;

// Zaznam o premennej / parametri v lokalnej tabulke rozsahov platnosti
typedef struct {
    const char* name; // identifikator v zdrojovom IFJ26
    char loc[32];     // cielove umiestnenie v IFJcode26 
    AstType type;     // datovy typ premennej
} Sym;

// Globalny stav generatora pocas prekladu jedneho programu
static Sym* g_syms = NULL;       // zasobnik aktualne viditelnych premennych (od vonkajsich po vnutorne)
static size_t g_nsyms = 0;       // aktualny pocet premennych v g_syms
static size_t g_cap_syms = 0;    // alokovana kapacita pola g_syms
static size_t* g_marks = NULL;   // zasobnik indexov oznacujucich zaciatok jednotlivych rozsahov
static size_t g_nmarks = 0;      // hlbka vnorenia rozsahov platnosti
static size_t g_cap_marks = 0;   // alokovana kapacita pola g_marks
static FuncSig* g_funcs = NULL;  // pole signatur vsetkych uzivatelskych funkcii
static size_t g_nfuncs = 0;      // pocet zaznamov v poli g_funcs
static int g_err = 0;            // kod internej chyby (0 = OK, 99 = chyba)
static int g_label = 0;          // pocitadlo pre generovanie unikatnych navesti
static int g_var_next = 0;       // pocitadlo lokalnych premennych (LF@%v0, LF@%v1, ..) v ramci funkcie
static int g_func_id = 0;        // unikatne cislo aktualnej funkcie

// Otvori novy rozsah platnosti ulozenim aktualneho poctu premennych na zasobnik znaciek
static void scope_enter(void)
{
    if (g_nmarks == g_cap_marks) {
        size_t cap = g_cap_marks ? g_cap_marks * 2 : 16;
        size_t* p = realloc(g_marks, cap * sizeof *p);
        if (!p) {
            g_err = 99;
            return;
        }
        g_marks = p;
        g_cap_marks = cap;
    }
    g_marks[g_nmarks++] = g_nsyms;
}

// Zavrie najvnutornejsi rozsah platnosti a zahodi vsetky premenne zadefinovane
static void scope_leave(void)
{
    if (g_nmarks > 0)
        g_nsyms = g_marks[--g_nmarks];
}

// Zaregistruje novu premennu alebo parameter v najvnutornejsom rozsahu platnosti
// Ak uz rovnake meno existuje vo vonkajsom bloku, tato nova polozka ho prekryje
static void sym_define(const char* name, const char* loc, AstType type)
{
    if (g_nsyms == g_cap_syms) {
        size_t cap = g_cap_syms ? g_cap_syms * 2 : 32;
        Sym* p = realloc(g_syms, cap * sizeof *p);
        if (!p) {
            g_err = 99;
            return;
        }
        g_syms = p;
        g_cap_syms = cap;
    }
    Sym* s = &g_syms[g_nsyms++];
    s->name = name;
    snprintf(s->loc, sizeof s->loc, "%s", loc);
    s->type = type;
}

static size_t count_decls(const AstNode* n);

// Spocita vsetky deklaracie premennych v zozname uzlov AST
static size_t count_list(const AstNodeList* l)
{
    size_t c = 0;
    for (size_t i = 0; i < l->count; i++)
        c += count_decls(l->items[i]);
    return c;
}

// Spocita celkovy pocet lokalnych premennych potrebnych v tele funkcie
// (1 pre kazde var/val + 3 pomocne premenne pre kazdy cyklus for
// Vdaka tomu mozeme vsetky DEFVAR vygenerovat raz na zaciatku
static size_t count_decls(const AstNode* n)
{
    if (!n)
        return 0;
    switch (n->kind) {
    case AST_BLOCK:
        return count_list(&n->as.block.statements);
    case AST_VAR_DECL:
        return 1 + count_decls(n->as.var_decl.initializer);
    case AST_ASSIGN:
        return count_decls(n->as.assign.value);
    case AST_RETURN:
        return count_decls(n->as.return_stmt.value);
    case AST_EXPR_STMT:
        return count_decls(n->as.expr_stmt.expression);
    case AST_WHILE:
        return count_decls(n->as.while_stmt.condition) + count_decls(n->as.while_stmt.body);
    case AST_FOR:
        return 3 + count_decls(n->as.for_stmt.from) + count_decls(n->as.for_stmt.to)
            + count_decls(n->as.for_stmt.step) + count_list(&n->as.for_stmt.guards)
            + count_decls(n->as.for_stmt.body);
    case AST_IF:
        return count_decls(n->as.if_node.condition) + count_decls(n->as.if_node.then_branch)
            + count_decls(n->as.if_node.else_branch);
    case AST_CALL:
        return count_list(&n->as.call.args);
    case AST_BINARY:
        return count_decls(n->as.binary.left) + count_decls(n->as.binary.right);
    case AST_UNARY:
        return count_decls(n->as.unary.operand);
    default:
        return 0;
    }
}

// Vygeneruje kompletny kod jednej uzivatelskej funkcie:
// prolog (LABEL, PUSHFRAME, DEFVAR LF@%retval a vsetkych LF@%v*)
// registraciu parametrov LF@%arg1..%argN a epilog ($$ret<id>, POPFRAME, RETURN)
static void gen_function(const AstNode* f)
{
    const AstNode* body = f->as.function.body;
    g_func_id = ++g_label;
    g_var_next = 0;
    size_t nvars = count_decls(body);

    printf("LABEL $%s\n", f->as.function.name);
    puts("PUSHFRAME");
    puts("DEFVAR LF@%retval");
    puts("MOVE LF@%retval nil@nil");
    for (size_t i = 0; i < nvars; i++)
        printf("DEFVAR LF@%%v%zu\n", i);

    scope_enter();
    for (size_t i = 0; i < f->as.function.params.count; i++) {
        const AstNode* p = f->as.function.params.items[i];
        char loc[32];
        snprintf(loc, sizeof loc, "LF@%%arg%zu", i + 1);
        sym_define(p->as.param.name, loc, p->as.param.type);
    }
    scope_leave();

    printf("LABEL $$ret%d\n", g_func_id);
    puts("POPFRAME");
    puts("RETURN");
}

// Zostavi tabulku signatur uzivatelskych funkcii (pre konverzie argumentov)
static void build_func_table(const AstNode* program)
{
    size_t n = program->as.program.functions.count;
    g_funcs = calloc(n ? n : 1, sizeof *g_funcs);
    if (!g_funcs) {
        g_err = 99;
        return;
    }
    for (size_t i = 0; i < n; i++) {
        const AstNode* f = program->as.program.functions.items[i];
        FuncSig* s = &g_funcs[g_nfuncs++];
        s->name = f->as.function.name;
        s->ret = f->as.function.return_type;
        s->nparams = f->as.function.params.count;
        s->ptypes = calloc(s->nparams ? s->nparams : 1, sizeof *s->ptypes);
        if (!s->ptypes) {
            g_err = 99;
            return;
        }
        for (size_t k = 0; k < s->nparams; k++)
            s->ptypes[k] = f->as.function.params.items[k]->as.param.type;
    }
}

// Vygeneruje cely program z korena AST v IFJcode26 na stdout
int gen_program(const AstNode* program)
{
    g_syms = NULL;
    g_nsyms = g_cap_syms = 0;
    g_marks = NULL;
    g_nmarks = g_cap_marks = 0;
    g_funcs = NULL;
    g_nfuncs = 0;
    g_err = 0;
    g_label = 0;

    if (!program || program->kind != AST_PROGRAM)
        return 99;

    build_func_table(program);
    const char* main_name = NULL;

    if (!g_err) {
        gen_init();
        gen_all_builtins();
        for (size_t i = 0; i < program->as.program.functions.count; i++) {
            const AstNode* f = program->as.program.functions.items[i];
            if (f->as.function.is_main)
                main_name = f->as.function.name;
            gen_function(f);
        }
        if (main_name)
            gen_entry(main_name);
        else
            g_err = 99;
    }

    for (size_t i = 0; i < g_nfuncs; i++)
        free(g_funcs[i].ptypes);
    free(g_funcs);
    free(g_syms);
    free(g_marks);
    return g_err;
}