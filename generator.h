// Projekt: prekladac IFJ26
// Subor: generator.h
// Autor: Adrián Staník (xstania00)

#ifndef GENERATOR_H
#define GENERATOR_H

#include "Ast.h"

void gen_init(void);
void gen_entry(const char* main_name);

void gen_builtin_readInt(void);
void gen_builtin_readDouble(void);
void gen_builtin_readLine(void);
void gen_builtin_print(void);
void gen_builtin_toInt(void);
void gen_builtin_strLength(void);
void gen_builtin_chr(void);
void gen_builtin_ord(void);
void gen_builtin_subStr(void);
void gen_builtin_toStr(void);
void gen_all_builtins(void);
void gen_builtin_readBoolean(void); 

int gen_program(const AstNode* program);

#endif