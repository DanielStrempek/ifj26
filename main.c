// Projekt: prekladac IFJ26
// Subor: main.c
// Autor: Daniel Strempek (xstremd00)
// Autor: Adrián Staník (xstania00)

#include <stdio.h>
#include "generator.h"

int main(void)
{
    gen_init();
    gen_all_builtins();
    gen_entry("main");
    return 0;
}
