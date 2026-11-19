// Projekt: prekladac IFJ26
// Subor: generator.c
// Autor: Adrián Staník (xstania00)

#include "generator.h"
#include <inttypes.h>
#include <stdio.h>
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

// Generuje vstavanu funkciu pre nacitanie pravdivostnej hodnoty z stdin (rozsirenie BOOLTHEN)
void gen_builtin_readBoolean(void)
{
    printf("LABEL $readBoolean\n");
    printf("PUSHFRAME\n");
    printf("DEFVAR LF@%%retval\n");
    printf("READ LF@%%retval bool\n");
    printf("JUMPIFNEQ $$readBoolean_end LF@%%retval nil@nil\n");
    printf("MOVE LF@%%retval bool@false\n");
    printf("LABEL $$readBoolean_end\n");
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
    gen_builtin_readBoolean();
}

// Zaznam o hlavicke uzivatelskej funkcie
typedef struct {
    const char* name; // nazov funkcie
    AstType ret; // navratovy typ funkcie
    size_t nparams; // pocet formalnych parametrov
    AstType* ptypes; // pole datovych typov jednotlivych parametrov
} FuncSig;

// Zaznam o premennej / parametri v lokalnej tabulke rozsahov platnosti
typedef struct {
    const char* name; // identifikator v zdrojovom IFJ26
    char loc[32]; // cielove umiestnenie v IFJcode26
    AstType type; // datovy typ premennej
} Sym;

// Globalny stav generatora pocas prekladu jedneho programu
static Sym* g_syms = NULL; // zasobnik aktualne viditelnych premennych (od vonkajsich po vnutorne)
static size_t g_nsyms = 0; // aktualny pocet premennych v g_syms
static size_t g_cap_syms = 0; // alokovana kapacita pola g_syms
static size_t* g_marks = NULL; // zasobnik indexov oznacujucich zaciatok jednotlivych rozsahov
static size_t g_nmarks = 0; // hlbka vnorenia rozsahov platnosti
static size_t g_cap_marks = 0; // alokovana kapacita pola g_marks
static FuncSig* g_funcs = NULL; // pole signatur vsetkych uzivatelskych funkcii
static size_t g_nfuncs = 0; // pocet zaznamov v poli g_funcs
static int g_err = 0; // kod internej chyby (0 = OK, 99 = chyba)
static int g_label = 0; // pocitadlo pre generovanie unikatnych navesti
static int g_var_next = 0; // pocitadlo lokalnych premennych (LF@%v0, LF@%v1, ..) v ramci funkcie
static int g_func_id = 0; // unikatne cislo aktualnej funkcie
static AstType g_ret_type = AST_TYPE_NONE; // navratovy typ prave generovanej funkcie

static void gen_expr(const AstNode* n);
static void gen_stmt(const AstNode* n);
static void gen_if_stmt(const AstNode* n);
static void gen_if_expr(const AstNode* n);
static void gen_call(const AstNode* n, int want_value);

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

// Najde premennu od najvnutornejsieho rozsahu smerom von
static Sym* sym_find(const char* name)
{
    for (size_t i = g_nsyms; i > 0; i--) {
        if (strcmp(g_syms[i - 1].name, name) == 0)
            return &g_syms[i - 1];
    }
    return NULL;
}

// Vyhlada uzivatelsku funkciu v tabulke signatur podla mena
static const FuncSig* func_find(const char* name)
{
    for (size_t i = 0; i < g_nfuncs; i++) {
        if (strcmp(g_funcs[i].name, name) == 0)
            return &g_funcs[i];
    }
    return NULL;
}

// Vrati navratovy typ vstavanej funkcie, alebo AST_TYPE_NONE pre vlastne funkcie
static AstType builtin_ret(const char* name)
{
    if (!strcmp(name, "readInt") || !strcmp(name, "toInt") || !strcmp(name, "strLength") || !strcmp(name, "ord"))
        return AST_TYPE_INT;
    if (!strcmp(name, "readDouble"))
        return AST_TYPE_DOUBLE;
    if (!strcmp(name, "readLine") || !strcmp(name, "toStr") || !strcmp(name, "subStr") || !strcmp(name, "chr"))
        return AST_TYPE_STRING;
    if (!strcmp(name, "print"))
        return AST_TYPE_UNIT;
    if (!strcmp(name, "readBoolean"))
        return AST_TYPE_BOOL;
    return AST_TYPE_NONE;
}

// Typ vyrazu: preferuje inferred_type zo semantickej analyzy, inak ho dopocita
static AstType expr_type(const AstNode* n)
{
    if (!n)
        return AST_TYPE_NONE;
    if (n->inferred_type != AST_TYPE_NONE)
        return n->inferred_type;
    switch (n->kind) {
    case AST_LITERAL:
        return n->as.literal.type;
    case AST_IDENTIFIER: {
        const Sym* s = sym_find(n->as.identifier.name);
        return s ? s->type : AST_TYPE_NONE;
    }
    case AST_CALL: {
        const FuncSig* f = func_find(n->as.call.callee);
        if (f && f->ret != AST_TYPE_NONE)
            return f->ret;
        return builtin_ret(n->as.call.callee);
    }
    case AST_UNARY:
        return n->as.unary.op == OP_NOT ? AST_TYPE_BOOL : expr_type(n->as.unary.operand);
    case AST_BINARY: {
        AstOp op = n->as.binary.op;
        if (op == OP_ADD || op == OP_SUB || op == OP_MUL || op == OP_DIV) {
            AstType l = expr_type(n->as.binary.left);
            AstType r = expr_type(n->as.binary.right);
            if (l == AST_TYPE_DOUBLE || r == AST_TYPE_DOUBLE)
                return AST_TYPE_DOUBLE;
            return l != AST_TYPE_NONE ? l : r;
        }
        return AST_TYPE_BOOL;
    }
    default:
        return AST_TYPE_NONE;
    }
}

// Implicitna konverzia Int -> Double (hodnota je na vrchole zasobnika)
static void coerce(AstType from, AstType to)
{
    if (to == AST_TYPE_DOUBLE && from == AST_TYPE_INT)
        puts("INT2FLOATS");
}

// Vypise retazcovu konstantu IFJcode26 vcitane escape sekvencii
static void print_string_const(const char* s)
{
    printf("string@");
    for (const unsigned char* p = (const unsigned char*)(s ? s : ""); *p; p++) {
        if (*p <= 32 || *p == 35 || *p == 92 || *p >= 127)
            printf("\\%03d", *p);
        else
            putchar(*p);
    }
}

// Vlozi hodnotu literalu
static void gen_literal(const AstNode* n)
{
    switch (n->as.literal.type) {
    case AST_TYPE_INT:
        printf("PUSHS int@%" PRId64 "\n", n->as.literal.value.int_value);
        break;
    case AST_TYPE_DOUBLE:
        printf("PUSHS float@%a\n", n->as.literal.value.double_value);
        break;
    case AST_TYPE_BOOL:
        printf("PUSHS bool@%s\n", n->as.literal.value.bool_value ? "true" : "false");
        break;
    case AST_TYPE_STRING:
        printf("PUSHS ");
        print_string_const(n->as.literal.value.string_value);
        putchar('\n');
        break;
    case AST_TYPE_UNIT:
        puts("PUSHS nil@nil");
        break;
    default:
        g_err = 99;
    }
}

// Unarny operator
static void gen_unary(const AstNode* n)
{
    AstNode* operand = n->as.unary.operand;
    gen_expr(operand);
    if (n->as.unary.op == OP_NOT) {
        puts("NOTS");
    } else {
        if (expr_type(operand) == AST_TYPE_DOUBLE)
            puts("PUSHS float@-0x1p+0");
        else
            puts("PUSHS int@-1");
        puts("MULS");
    }
}

// Binarny operator (&& a || sa vyhodnocuju skratovo)
static void gen_binary(const AstNode* n)
{
    AstOp op = n->as.binary.op;
    const AstNode* left = n->as.binary.left;
    const AstNode* right = n->as.binary.right;

    if (op == OP_AND || op == OP_OR) {
        int id = ++g_label;
        const char* skip = op == OP_AND ? "false" : "true";
        gen_expr(left);
        puts("POPS GF@%t1");
        printf("JUMPIFEQ $$sc%d GF@%%t1 bool@%s\n", id, skip);
        gen_expr(right);
        printf("JUMP $$ce%d\n", id);
        printf("LABEL $$sc%d\n", id);
        printf("PUSHS bool@%s\n", skip);
        printf("LABEL $$ce%d\n", id);
        return;
    }

    AstType lt = expr_type(left);
    AstType rt = expr_type(right);
    AstType t = lt;
    if (lt == AST_TYPE_DOUBLE || rt == AST_TYPE_DOUBLE)
        t = AST_TYPE_DOUBLE;
    else if (lt == AST_TYPE_NONE)
        t = rt;
    else if (rt == AST_TYPE_STRING)
        t = AST_TYPE_STRING;

    gen_expr(left);
    coerce(lt, t);
    gen_expr(right);
    coerce(rt, t);

    switch (op) {
    case OP_ADD:
        if (t == AST_TYPE_STRING) {
            puts("POPS GF@%t2");
            puts("POPS GF@%t1");
            puts("CONCAT GF@%t1 GF@%t1 GF@%t2");
            puts("PUSHS GF@%t1");
        } else {
            puts("ADDS");
        }
        break;
    case OP_SUB:
        puts("SUBS");
        break;
    case OP_MUL:
        puts("MULS");
        break;
    case OP_DIV:
        puts(t == AST_TYPE_DOUBLE ? "DIVS" : "IDIVS");
        break;
    case OP_LT:
        puts("LTS");
        break;
    case OP_GT:
        puts("GTS");
        break;
    case OP_LE:
        puts("GTS");
        puts("NOTS");
        break;
    case OP_GE:
        puts("LTS");
        puts("NOTS");
        break;
    case OP_EQ:
        puts("EQS");
        break;
    case OP_NE:
        puts("EQS");
        puts("NOTS");
        break;
    default:
        g_err = 99;
    }
}

// volanie funkcie, argumenty sa najprv vyhodnotia na zasobnik,
// az potom sa vytvori docasny ramec, aby ho vnorene volania neprepisali
static void gen_call(const AstNode* n, int want_value)
{
    const char* name = n->as.call.callee;
    const FuncSig* f = func_find(name);
    size_t argc = n->as.call.args.count;

    for (size_t i = 0; i < argc; i++) {
        const AstNode* arg = n->as.call.args.items[i];
        gen_expr(arg);
        if (f && i < f->nparams)
            coerce(expr_type(arg), f->ptypes[i]);
    }
    puts("CREATEFRAME");
    for (size_t i = 1; i <= argc; i++)
        printf("DEFVAR TF@%%arg%zu\n", i);
    for (size_t i = argc; i >= 1; i--)
        printf("POPS TF@%%arg%zu\n", i);
    printf("CALL $%s\n", name);
    if (want_value)
        puts("PUSHS TF@%retval");
}

// Vyhodnoti vyraz a jeho hodnotu necha na vrchole zasobnika
static void gen_expr(const AstNode* n)
{
    if (!n) {
        g_err = 99;
        return;
    }
    switch (n->kind) {
    case AST_LITERAL:
        gen_literal(n);
        break;
    case AST_IDENTIFIER: {
        const Sym* s = sym_find(n->as.identifier.name);
        if (!s) {
            g_err = 99;
            return;
        }
        printf("PUSHS %s\n", s->loc);
        break;
    }
    case AST_CALL:
        gen_call(n, 1);
        break;
    case AST_UNARY:
        gen_unary(n);
        break;
    case AST_BINARY:
        gen_binary(n);
        break;
    case AST_IF:
        gen_if_expr(n);
        break;
    default:
        g_err = 99;
    }
}

// Vyhodnoti podmienku a ak neplati, skoci na navestie $$<prefix><id>
static void gen_cond_jump(const AstNode* cond, const char* prefix, int id)
{
    gen_expr(cond);
    puts("POPS GF@%t1");
    printf("JUMPIFNEQ $$%s%d GF@%%t1 bool@true\n", prefix, id);
}

// Naposledy zapisana polozka bloku alebo vetvy, ktorej hodnota je vysledkom
static void gen_last_value(const AstNode* n, AstType target)
{
    switch (n->kind) {
    case AST_EXPR_STMT:
        gen_last_value(n->as.expr_stmt.expression, target);
        break;
    case AST_IF:
        if (n->as.if_node.else_branch) {
            gen_if_expr(n);
            coerce(expr_type(n), target);
        } else {
            gen_if_stmt(n);
            puts("PUSHS nil@nil");
        }
        break;
    case AST_CALL:
    case AST_BINARY:
    case AST_UNARY:
    case AST_LITERAL:
    case AST_IDENTIFIER:
        gen_expr(n);
        coerce(expr_type(n), target);
        break;
    default:
        gen_stmt(n);
        puts("PUSHS nil@nil");
    }
}

// Vetva v pozicii hodnoty, necha hodnotu na zasobniku
static void gen_value_node(const AstNode* n, AstType target)
{
    scope_enter();
    if (n->kind == AST_BLOCK) {
        size_t cnt = n->as.block.statements.count;
        for (size_t i = 0; i + 1 < cnt; i++)
            gen_stmt(n->as.block.statements.items[i]);
        if (cnt > 0)
            gen_last_value(n->as.block.statements.items[cnt - 1], target);
        else
            puts("PUSHS nil@nil");
    } else {
        gen_last_value(n, target);
    }
    scope_leave();
}

// If v pozicii vyrazu (vysledkom je hodnota vykonanej vetvy)
static void gen_if_expr(const AstNode* n)
{
    int id = ++g_label;
    AstType target = n->inferred_type;
    gen_cond_jump(n->as.if_node.condition, "ie", id);
    gen_value_node(n->as.if_node.then_branch, target);
    printf("JUMP $$ix%d\n", id);
    printf("LABEL $$ie%d\n", id);
    if (n->as.if_node.else_branch)
        gen_value_node(n->as.if_node.else_branch, target);
    else
        puts("PUSHS nil@nil");
    printf("LABEL $$ix%d\n", id);
}

// Vetva prikazu if / cyklu: blok alebo jeden prikaz vo vlastnom rozsahu
static void gen_branch(const AstNode* n)
{
    scope_enter();
    gen_stmt(n);
    scope_leave();
}

// If v pozicii prikazu
static void gen_if_stmt(const AstNode* n)
{
    int id = ++g_label;
    gen_cond_jump(n->as.if_node.condition, "ie", id);
    gen_branch(n->as.if_node.then_branch);
    if (n->as.if_node.else_branch) {
        printf("JUMP $$ix%d\n", id);
        printf("LABEL $$ie%d\n", id);
        gen_branch(n->as.if_node.else_branch);
        printf("LABEL $$ix%d\n", id);
    } else {
        printf("LABEL $$ie%d\n", id);
    }
}

// Cyklus while
static void gen_while(const AstNode* n)
{
    int id = ++g_label;
    printf("LABEL $$ws%d\n", id);
    gen_cond_jump(n->as.while_stmt.condition, "we", id);
    gen_branch(n->as.while_stmt.body);
    printf("JUMP $$ws%d\n", id);
    printf("LABEL $$we%d\n", id);
}

// Cyklus for: medze a krok sa vyhodnotia raz pred prvou iteraciou
// Smer cyklu sa urcuje podla znamienka kroku za behu, nulovy krok = chyba 40
static void gen_for(const AstNode* n)
{
    int id = ++g_label;
    int vi = g_var_next++;
    int ve = g_var_next++;
    int vs = g_var_next++;

    gen_expr(n->as.for_stmt.from);
    printf("POPS LF@%%v%d\n", vi);
    gen_expr(n->as.for_stmt.to);
    printf("POPS LF@%%v%d\n", ve);
    if (n->as.for_stmt.step) {
        gen_expr(n->as.for_stmt.step);
        printf("POPS LF@%%v%d\n", vs);
        printf("JUMPIFEQ $$exit40 LF@%%v%d int@0\n", vs);
    } else {
        printf("MOVE LF@%%v%d int@1\n", vs);
    }

    int incl = n->as.for_stmt.inclusive_end;
    printf("LABEL $$fs%d\n", id);
    if (n->as.for_stmt.step) {
        printf("LT GF@%%t1 LF@%%v%d int@0\n", vs);
        printf("JUMPIFEQ $$fn%d GF@%%t1 bool@true\n", id);
    }
    // kladny krok
    if (incl) {
        printf("GT GF@%%t1 LF@%%v%d LF@%%v%d\n", vi, ve);
        printf("JUMPIFEQ $$fe%d GF@%%t1 bool@true\n", id);
    } else {
        printf("LT GF@%%t1 LF@%%v%d LF@%%v%d\n", vi, ve);
        printf("JUMPIFEQ $$fe%d GF@%%t1 bool@false\n", id);
    }
    if (n->as.for_stmt.step) {
        printf("JUMP $$fb%d\n", id);
        printf("LABEL $$fn%d\n", id);
        // zaporny krok
        if (incl) {
            printf("LT GF@%%t1 LF@%%v%d LF@%%v%d\n", vi, ve);
            printf("JUMPIFEQ $$fe%d GF@%%t1 bool@true\n", id);
        } else {
            printf("GT GF@%%t1 LF@%%v%d LF@%%v%d\n", vi, ve);
            printf("JUMPIFEQ $$fe%d GF@%%t1 bool@false\n", id);
        }
        printf("LABEL $$fb%d\n", id);
    }

    scope_enter();
    char loc[32];
    snprintf(loc, sizeof loc, "LF@%%v%d", vi);
    sym_define(n->as.for_stmt.iterator_name, loc, AST_TYPE_INT);
    for (size_t i = 0; i < n->as.for_stmt.guards.count; i++)
        gen_cond_jump(n->as.for_stmt.guards.items[i], "fx", id);
    gen_branch(n->as.for_stmt.body);
    scope_leave();

    printf("LABEL $$fx%d\n", id);
    printf("ADD LF@%%v%d LF@%%v%d LF@%%v%d\n", vi, vi, vs);
    printf("JUMP $$fs%d\n", id);
    printf("LABEL $$fe%d\n", id);
}

// Zahodi vysledok vyrazu pouziteho ako prikaz
static void gen_discard(const AstNode* e)
{
    if (e->kind == AST_CALL) {
        gen_call(e, 0);
    } else if (e->kind == AST_IF) {
        gen_if_stmt(e);
    } else {
        gen_expr(e);
        puts("POPS GF@%t1");
    }
}

// Vygeneruje kod pre jeden prikaz
static void gen_stmt(const AstNode* n)
{
    if (!n) {
        g_err = 99;
        return;
    }
    switch (n->kind) {
    case AST_BLOCK:
        scope_enter();
        for (size_t i = 0; i < n->as.block.statements.count; i++)
            gen_stmt(n->as.block.statements.items[i]);
        scope_leave();
        break;
    case AST_VAR_DECL: {
        AstType dt = n->as.var_decl.declared_type;
        AstType it = expr_type(n->as.var_decl.initializer);
        gen_expr(n->as.var_decl.initializer);
        if (dt == AST_TYPE_DOUBLE)
            coerce(it, dt);
        char loc[32];
        snprintf(loc, sizeof loc, "LF@%%v%d", g_var_next++);
        printf("POPS %s\n", loc);
        sym_define(n->as.var_decl.name, loc, dt != AST_TYPE_NONE ? dt : it);
        break;
    }
    case AST_ASSIGN: {
        const Sym* s = sym_find(n->as.assign.name);
        if (!s) {
            g_err = 99;
            return;
        }
        gen_expr(n->as.assign.value);
        coerce(expr_type(n->as.assign.value), s->type);
        printf("POPS %s\n", s->loc);
        break;
    }
    case AST_RETURN:
        if (n->as.return_stmt.value) {
            gen_expr(n->as.return_stmt.value);
            if (g_ret_type == AST_TYPE_UNIT) {
                puts("POPS GF@%t1");
            } else {
                coerce(expr_type(n->as.return_stmt.value), g_ret_type);
                puts("POPS LF@%retval");
            }
        }
        printf("JUMP $$ret%d\n", g_func_id);
        break;
    case AST_EXPR_STMT:
        gen_discard(n->as.expr_stmt.expression);
        break;
    case AST_WHILE:
        gen_while(n);
        break;
    case AST_FOR:
        gen_for(n);
        break;
    case AST_IF:
        gen_if_stmt(n);
        break;
    case AST_CALL:
    case AST_BINARY:
    case AST_UNARY:
    case AST_LITERAL:
    case AST_IDENTIFIER:
        gen_discard(n);
        break;
    default:
        g_err = 99;
    }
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

static void gen_result_stmt(const AstNode* n)
{
    const AstNode* e = n;
    if (n->kind == AST_EXPR_STMT)
        e = n->as.expr_stmt.expression;

    int is_value = 0;
    switch (e->kind) {
    case AST_CALL:
    case AST_BINARY:
    case AST_UNARY:
    case AST_LITERAL:
    case AST_IDENTIFIER:
        is_value = 1;
        break;
    case AST_IF:
        is_value = e->as.if_node.else_branch != NULL;
        break;
    default:
        break;
    }

    if (!is_value) {
        gen_stmt(n);
        return;
    }
    gen_expr(e);
    if (g_ret_type == AST_TYPE_UNIT) {
        puts("POPS GF@%t1");
    } else {
        coerce(expr_type(e), g_ret_type);
        puts("POPS LF@%retval");
    }
}

// Vygeneruje kompletny kod jednej uzivatelskej funkcie:
// prolog (LABEL, PUSHFRAME, DEFVAR LF@%retval a vsetkych LF@%v*)
// registraciu parametrov LF@%arg1..%argN a epilog ($$ret<id>, POPFRAME, RETURN)
static void gen_function(const AstNode* f)
{
    const AstNode* body = f->as.function.body;
    g_ret_type = f->as.function.return_type;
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
    if (body) {
        if (body->kind == AST_BLOCK) {
            scope_enter();
            size_t cnt = body->as.block.statements.count;
            for (size_t i = 0; i + 1 < cnt; i++)
                gen_stmt(body->as.block.statements.items[i]);
            if (cnt > 0)
                gen_result_stmt(body->as.block.statements.items[cnt - 1]);
            scope_leave();
        } else {
            gen_result_stmt(body);
        }
    }
    scope_leave();

    if ((size_t)g_var_next != nvars)
        g_err = 99;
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