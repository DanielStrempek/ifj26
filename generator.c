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

typedef struct {
    const char* name;
    AstType ret;
    size_t nparams;
    AstType* ptypes;
} FuncSig;

// Globalny stav generatora pocas prekladu jedneho programu
static FuncSig* g_funcs = NULL;
static size_t g_nfuncs = 0;
static int g_err = 0;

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
    g_funcs = NULL;
    g_nfuncs = 0;
    g_err = 0;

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
        }
        if (main_name)
            gen_entry(main_name);
        else
            g_err = 99;
    }

    for (size_t i = 0; i < g_nfuncs; i++)
        free(g_funcs[i].ptypes);
    free(g_funcs);
    return g_err;
}