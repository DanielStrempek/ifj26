// Projekt: prekladac IFJ26
// Subor: scanner.c
// Autor: Daniel Strempek (xstremd00)

#include "scanner.h"
#include "dstring.h"
#include "stack.h"

#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// cislo aktualneho riadku vstupu
static int line = 1;

// spodna vrstva je na zaciatku fyzickeho riadku
static bool at_line_start = true;

// pocet medzier na zaciatku aktualneho riadku
static int line_indent = 0;

// token je prvy na fyzickom riadku
static bool first_on_line = false;

// zisti ci je slovo klucove slovo a vrati jeho typ tokenu
// ak to nie je klucove slovo vrati TOKEN_IDENTIFIER
static TokenType keyword_type(const char* word)
{
    if (strcmp(word, "def") == 0) {
        return TOKEN_KW_DEF;
    } else if (strcmp(word, "do") == 0) {
        return TOKEN_KW_DO;
    } else if (strcmp(word, "Double") == 0) {
        return TOKEN_KW_DOUBLE;
    } else if (strcmp(word, "else") == 0) {
        return TOKEN_KW_ELSE;
    } else if (strcmp(word, "if") == 0) {
        return TOKEN_KW_IF;
    } else if (strcmp(word, "import") == 0) {
        return TOKEN_KW_IMPORT;
    } else if (strcmp(word, "Int") == 0) {
        return TOKEN_KW_INT;
    } else if (strcmp(word, "return") == 0) {
        return TOKEN_KW_RETURN;
    } else if (strcmp(word, "String") == 0) {
        return TOKEN_KW_STRING;
    } else if (strcmp(word, "then") == 0) {
        return TOKEN_KW_THEN;
    } else if (strcmp(word, "Unit") == 0) {
        return TOKEN_KW_UNIT;
    } else if (strcmp(word, "val") == 0) {
        return TOKEN_KW_VAL;
    } else if (strcmp(word, "var") == 0) {
        return TOKEN_KW_VAR;
    } else if (strcmp(word, "while") == 0) {
        return TOKEN_KW_WHILE;
    } else if (strcmp(word, "Boolean") == 0) {
        return TOKEN_KW_BOOLEAN;
    } else if (strcmp(word, "false") == 0) {
        return TOKEN_KW_FALSE;
    } else if (strcmp(word, "for") == 0) {
        return TOKEN_KW_FOR;
    } else if (strcmp(word, "true") == 0) {
        return TOKEN_KW_TRUE;
    } else {
        return TOKEN_IDENTIFIER;
    }
}

// precita identifikator alebo klucove slovo prvy znak c uz je precitany
// vrati 0 ak je vsetko v poriadku 1 pri lexikalnej chybe 99 pri chybe alokacie pamate
static int read_word(Token* token, int c)
{
    DString s;
    if (!dstring_init(&s)) {
        return 99;
    }

    // citame kym znaky patria do mena
    while (isalpha(c) || isdigit(c) || c == '_') {
        if (!dstring_add_char(&s, c)) {
            dstring_free(&s);
            return 99;
        }
        c = getchar();
    }
    // prvy znak ktory do mena nepatri vratime na vstup
    ungetc(c, stdin);

    // samotne '_' nie je identifikator
    if (strcmp(s.data, "_") == 0) {
        fprintf(stderr, "Lexikalna chyba na riadku %d: samotne '_' nie je identifikator\n", line);
        dstring_free(&s);
        return 1;
    }

    token->type = keyword_type(s.data);

    // identifikator si uchova kopiu textu
    if (token->type == TOKEN_IDENTIFIER) {
        token->text = dstring_copy(&s);
        if (token->text == NULL) {
            dstring_free(&s);
            return 99;
        }
    }

    dstring_free(&s);
    return 0;
}

// stavy automatu pre cisla
typedef enum {
    CELE_CISLO,
    NULA,
    NEPLATNE,
    DOT,
    NEPL_DES,
    DESATINNE,
    PODCIARK_DES,
    NEPL_EXP,
    NEPL_EXP_2,
    EXP,
    PODCIARK_EXP,
    PRIPONA
} NumberState;

// ulozi cele cislo z retazca do tokenu a uvolni retazec
static int finish_int(Token* token, DString* s)
{
    token->type = TOKEN_INT;
    token->int_value = strtoll(s->data, NULL, 10);
    dstring_free(s);
    return 0;
}

// ulozi desatinne cislo z retazca do tokenu a uvolni retazec
static int finish_float(Token* token, DString* s)
{
    token->type = TOKEN_FLOAT;
    token->float_value = strtod(s->data, NULL);
    dstring_free(s);
    return 0;
}

// vypise chybu v zapise cisla a uvolni retazec
static int number_error(DString* s)
{
    fprintf(stderr, "Lexikalna chyba na riadku %d: chybny zapis cisla\n", line);
    dstring_free(s);
    return 1;
}

// precita cele alebo desatinne cislo alebo bodku prvy znak c uz je precitany
// vrati 0 ak je vsetko v poriadku 1 pri lexikalnej chybe 99 pri chybe alokacie pamate
static int read_number(Token* token, int c)
{
    DString s;
    if (!dstring_init(&s)) {
        return 99;
    }

    // pociatocny stav podla prveho znaku
    NumberState state;
    if (c == '0') {
        state = NULA;
    } else if (c == '.') {
        state = DOT;
    } else {
        state = CELE_CISLO;
    }

    while (true) {
        // znak do textu cisla okrem _ a pripony d D
        if (c != '_' && c != 'd' && c != 'D') {
            if (!dstring_add_char(&s, c)) {
                dstring_free(&s);
                return 99;
            }
        }

        c = getchar();

        switch (state) {
        case CELE_CISLO:
            if (isdigit(c)) {
                state = CELE_CISLO;
            } else if (c == '_') {
                state = NEPLATNE;
            } else if (c == '.') {
                state = NEPL_DES;
            } else if (c == 'e' || c == 'E') {
                state = NEPL_EXP;
            } else {
                ungetc(c, stdin);
                return finish_int(token, &s);
            }
            break;

        case NULA:
            if (isdigit(c) || c == '_') {
                // prechod do stavu CHYBA
                return number_error(&s);
            } else if (c == '.') {
                state = NEPL_DES;
            } else if (c == 'e' || c == 'E') {
                state = NEPL_EXP;
            } else {
                ungetc(c, stdin);
                return finish_int(token, &s);
            }
            break;

        case NEPLATNE:
            if (c == '_') {
                state = NEPLATNE;
            } else if (isdigit(c)) {
                state = CELE_CISLO;
            } else {
                return number_error(&s);
            }
            break;

        case DOT:
            if (isdigit(c)) {
                state = DESATINNE;
            } else {
                // samotna bodka
                ungetc(c, stdin);
                dstring_free(&s);
                token->type = TOKEN_DOT;
                return 0;
            }
            break;

        case NEPL_DES:
            if (isdigit(c)) {
                state = DESATINNE;
            } else {
                return number_error(&s);
            }
            break;

        case DESATINNE:
            if (isdigit(c)) {
                state = DESATINNE;
            } else if (c == '_') {
                state = PODCIARK_DES;
            } else if (c == 'e' || c == 'E') {
                state = NEPL_EXP;
            } else if (c == 'd' || c == 'D') {
                state = PRIPONA;
            } else {
                ungetc(c, stdin);
                return finish_float(token, &s);
            }
            break;

        case PODCIARK_DES:
            if (c == '_') {
                state = PODCIARK_DES;
            } else if (isdigit(c)) {
                state = DESATINNE;
            } else {
                return number_error(&s);
            }
            break;

        case NEPL_EXP:
            if (c == '+' || c == '-') {
                state = NEPL_EXP_2;
            } else if (isdigit(c)) {
                state = EXP;
            } else {
                return number_error(&s);
            }
            break;

        case NEPL_EXP_2:
            if (isdigit(c)) {
                state = EXP;
            } else {
                return number_error(&s);
            }
            break;

        case EXP:
            if (isdigit(c)) {
                state = EXP;
            } else if (c == '_') {
                state = PODCIARK_EXP;
            } else if (c == 'd' || c == 'D') {
                state = PRIPONA;
            } else {
                ungetc(c, stdin);
                return finish_float(token, &s);
            }
            break;

        case PODCIARK_EXP:
            if (c == '_') {
                state = PODCIARK_EXP;
            } else if (isdigit(c)) {
                state = EXP;
            } else {
                return number_error(&s);
            }
            break;

        case PRIPONA:
            // z pripony nevedie ziadna sipka
            ungetc(c, stdin);
            return finish_float(token, &s);
        }
    }
}

// stavy automatu pre retazce
typedef enum {
    PRAZDNY_STR,
    PRAZDNY_STR_2,
    STRING,
    LOMKA,
    VIACRIADKOVY,
    UVODZOVKY_1,
    UVODZOVKY_2
} StringState;

// prida znak do retazca pri chybe alokacie retazec uvolni
static bool string_add(DString* s, char c)
{
    if (!dstring_add_char(s, c)) {
        dstring_free(s);
        return false;
    }
    return true;
}

// ulozi kopiu retazca do tokenu a uvolni retazec
static int finish_string(Token* token, DString* s)
{
    token->type = TOKEN_STRING;
    token->text = dstring_copy(s);
    dstring_free(s);
    if (token->text == NULL) {
        return 99;
    }
    return 0;
}

// vypise chybu v retazci a uvolni retazec
static int string_error(DString* s, const char* message)
{
    fprintf(stderr, "Lexikalna chyba na riadku %d: %s\n", line, message);
    dstring_free(s);
    return 1;
}

// precita retazcovy literal prva uvodzovka uz je precitana
// vrati 0 ak je vsetko v poriadku 1 pri lexikalnej chybe 99 pri chybe alokacie pamate
static int read_string(Token* token)
{
    DString s;
    if (!dstring_init(&s)) {
        return 99;
    }

    StringState state = PRAZDNY_STR;

    while (true) {
        int c = getchar();

        switch (state) {
        case PRAZDNY_STR:
            if (c == '"') {
                state = PRAZDNY_STR_2;
            } else if (c == '\\') {
                state = LOMKA;
            } else if (c == '\n' || c == EOF) {
                return string_error(&s, "neukonceny retazec");
            } else {
                if (!string_add(&s, c)) {
                    return 99;
                }
                state = STRING;
            }
            break;

        case STRING:
            if (c == '"') {
                // prechod do stavu STRING_KONIEC
                return finish_string(token, &s);
            } else if (c == '\\') {
                state = LOMKA;
            } else if (c == '\n' || c == EOF) {
                return string_error(&s, "neukonceny retazec");
            } else {
                if (!string_add(&s, c)) {
                    return 99;
                }
            }
            break;

        case LOMKA:
            // escape sekvenciu nahradime skutocnym znakom
            if (c == 'n') {
                c = '\n';
            } else if (c == 't') {
                c = '\t';
            } else if (c == 'r') {
                c = '\r';
            } else if (c != '\\' && c != '"') {
                return string_error(&s, "chybna escape sekvencia");
            }
            if (!string_add(&s, c)) {
                return 99;
            }
            state = STRING;
            break;

        case PRAZDNY_STR_2:
            if (c == '"') {
                state = VIACRIADKOVY;
            } else {
                // prazdny retazec
                ungetc(c, stdin);
                return finish_string(token, &s);
            }
            break;

        case VIACRIADKOVY:
            if (c == '"') {
                state = UVODZOVKY_1;
            } else if (c == EOF) {
                return string_error(&s, "neukonceny viacriadkovy retazec");
            } else {
                if (c == '\n') {
                    line++;
                }
                if (!string_add(&s, c)) {
                    return 99;
                }
            }
            break;

        case UVODZOVKY_1:
            if (c == '"') {
                state = UVODZOVKY_2;
            } else if (c == EOF) {
                return string_error(&s, "neukonceny viacriadkovy retazec");
            } else {
                // jedna uvodzovka patri do textu
                if (c == '\n') {
                    line++;
                }
                if (!string_add(&s, '"') || !string_add(&s, c)) {
                    return 99;
                }
                state = VIACRIADKOVY;
            }
            break;

        case UVODZOVKY_2:
            if (c == '"') {
                // prechod do stavu UVODZOVKY_3
                return finish_string(token, &s);
            } else if (c == EOF) {
                return string_error(&s, "neukonceny viacriadkovy retazec");
            } else {
                // dve uvodzovky patria do textu
                if (c == '\n') {
                    line++;
                }
                if (!string_add(&s, '"') || !string_add(&s, '"') || !string_add(&s, c)) {
                    return 99;
                }
                state = VIACRIADKOVY;
            }
            break;
        }
    }
}

// stavy automatu pre blokovy komentar
typedef enum {
    BLOK,
    END_BLOK,
    BLOK_LOMKA
} CommentState;

// preskoci blokovy komentar zaciatok /* uz je precitany
// vrati 0 ak je vsetko v poriadku 1 pri lexikalnej chybe
static int skip_block_comment(void)
{
    CommentState state = BLOK;
    int depth = 1;
    bool newline = false;

    while (depth > 0) {
        int c = getchar();

        if (c == EOF) {
            fprintf(stderr, "Lexikalna chyba na riadku %d: neukonceny komentar\n", line);
            return 1;
        }
        if (c == '\n') {
            line++;
            newline = true;
        }

        switch (state) {
        case BLOK:
            if (c == '*') {
                state = END_BLOK;
            } else if (c == '/') {
                state = BLOK_LOMKA;
            } else {
                state = BLOK;
            }
            break;

        case END_BLOK:
            if (c == '/') {
                depth--;
                state = BLOK;
            } else if (c == '*') {
                state = END_BLOK;
            } else {
                state = BLOK;
            }
            break;

        case BLOK_LOMKA:
            if (c == '*') {
                depth++;
                state = BLOK;
            } else if (c == '/') {
                state = BLOK_LOMKA;
            } else {
                state = BLOK;
            }
            break;
        }
    }

    // za komentarom s koncom riadku mozu byt iba medzery
    if (newline) {
        int c = getchar();
        while (c == ' ') {
            c = getchar();
        }
        if (c != '\n' && c != EOF) {
            fprintf(stderr, "Lexikalna chyba na riadku %d: token za viacriadkovym komentarom\n", line);
            return 1;
        }
        ungetc(c, stdin);
    }

    return 0;
}

// vypise chybu v @main
static int at_main_error(void)
{
    fprintf(stderr, "Lexikalna chyba na riadku %d: za '@' musi nasledovat main\n", line);
    return 1;
}

// spodna vrstva precita dalsi token bez INDENT a DEDENT
// vrati 0 ak je vsetko v poriadku 1 pri lexikalnej chybe 99 pri chybe alokacie pamate
static int read_token(Token* token)
{
    // vynulujeme token
    token->text = NULL;
    token->int_value = 0;
    token->float_value = 0.0;
    first_on_line = false;

    int c = getchar();

    // medzery na zaciatku riadku urcuju odsadenie
    bool tab = false;
    if (at_line_start) {
        line_indent = 0;
        while (c == ' ' || c == '\t') {
            if (c == '\t') {
                tab = true;
            }
            line_indent++;
            c = getchar();
        }
    }

    // medzery a komentare medzi tokenmi preskocime
    while (true) {
        if (c == ' ' || c == '\t') {
            c = getchar();
        } else if (c == '/') {
            int next = getchar();
            if (next == '/') {
                // riadkovy komentar az po koniec riadku
                while (c != '\n' && c != EOF) {
                    c = getchar();
                }
            } else if (next == '*') {
                int result = skip_block_comment();
                if (result != 0) {
                    return result;
                }
                c = getchar();
            } else {
                // delenie
                ungetc(next, stdin);
                break;
            }
        } else {
            break;
        }
    }

    // tabulator na zaciatku neprazdneho riadku
    if (c != '\n' && c != EOF) {
        if (tab) {
            fprintf(stderr, "Lexikalna chyba na riadku %d: tabulator v odsadeni\n", line);
            return 1;
        }
        first_on_line = at_line_start;
        at_line_start = false;
    }

    token->line = line;

    // koniec suboru
    if (c == EOF) {
        token->type = TOKEN_EOF;
        return 0;
    }

    // koniec riadku
    if (c == '\n') {
        token->type = TOKEN_EOL;
        line++;
        at_line_start = true;
        return 0;
    }

    // identifikator alebo klucove slovo
    if (isalpha(c) || c == '_') {
        return read_word(token, c);
    }

    // cislo alebo bodka
    if (isdigit(c) || c == '.') {
        return read_number(token, c);
    }

    // retazec
    if (c == '"') {
        return read_string(token);
    }

    // @main
    if (c == '@') {
        // stav MAIN
        if (getchar() != 'm') {
            return at_main_error();
        }
        // stav MAIN_1
        if (getchar() != 'a') {
            return at_main_error();
        }
        // stav MAIN_2
        if (getchar() != 'i') {
            return at_main_error();
        }
        // stav MAIN_3
        if (getchar() != 'n') {
            return at_main_error();
        }
        // stav MAIN_4 za @main nesmie pokracovat meno
        c = getchar();
        if (isalpha(c) || isdigit(c) || c == '_') {
            return at_main_error();
        }
        ungetc(c, stdin);
        token->type = TOKEN_AT_MAIN;
        return 0;
    }

    // < alebo <=
    if (c == '<') {
        c = getchar();
        if (c == '=') {
            token->type = TOKEN_LESS_EQUAL;
        } else if (c == '-') {
            token->type = TOKEN_ARROW;
        } else {
            ungetc(c, stdin);
            token->type = TOKEN_LESS;
        }
        return 0;
    }

    // > alebo >=
    if (c == '>') {
        c = getchar();
        if (c == '=') {
            token->type = TOKEN_GREATER_EQUAL;
        } else {
            ungetc(c, stdin);
            token->type = TOKEN_GREATER;
        }
        return 0;
    }

    // = alebo ==
    if (c == '=') {
        c = getchar();
        if (c == '=') {
            token->type = TOKEN_EQUAL;
        } else {
            ungetc(c, stdin);
            token->type = TOKEN_ASSIGN;
        }
        return 0;
    }

    // ! alebo !=
    if (c == '!') {
        c = getchar();
        if (c == '=') {
            token->type = TOKEN_NOT_EQUAL;
        } else {
            ungetc(c, stdin);
            token->type = TOKEN_NOT;
        }
        return 0;
    }

    // && (samotny & nie je platny token)
    if (c == '&') {
        c = getchar();
        if (c == '&') {
            token->type = TOKEN_AND;
        } else {
            fprintf(stderr, "Lexikalna chyba na riadku %d: za '&' musi nasledovat '&'\n", line);
            return 1;
        }
        return 0;
    }

    // || (samotny | nie je platny token)
    if (c == '|') {
        c = getchar();
        if (c == '|') {
            token->type = TOKEN_OR;
        } else {
            fprintf(stderr, "Lexikalna chyba na riadku %d: za '|' musi nasledovat '|'\n", line);
            return 1;
        }
        return 0;
    }

    // jednoznakove tokeny
    if (c == '+') {
        token->type = TOKEN_PLUS;
    } else if (c == '-') {
        token->type = TOKEN_MINUS;
    } else if (c == '*') {
        token->type = TOKEN_MUL;
    } else if (c == '/') {
        token->type = TOKEN_DIV;
    } else if (c == '(') {
        token->type = TOKEN_LPAREN;
    } else if (c == ')') {
        token->type = TOKEN_RPAREN;
    } else if (c == ',') {
        token->type = TOKEN_COMMA;
    } else if (c == ':') {
        token->type = TOKEN_COLON;
    } else if (c == ';') {
        token->type = TOKEN_SEMICOLON;
    } else {
        fprintf(stderr, "Lexikalna chyba na riadku %d: neznamy znak '%c'\n", line, c);
        return 1;
    }
    return 0;
}

// zasobnik urovni odsadenia
static IntStack indents;
static bool indents_ready = false;

// pocet DEDENT tokenov ktore este treba vratit
static int pending_dedents = 0;

// odlozeny token
static Token saved;
static bool have_saved = false;

// nasledujuci token je prvy na logickom riadku
static bool line_start = true;

// pocet otvorenych zatvoriek
static int paren_depth = 0;

// nastavi token bez hodnoty zadaneho typu
static void simple_token(Token* token, TokenType type)
{
    token->type = type;
    token->text = NULL;
    token->int_value = 0;
    token->float_value = 0.0;
    token->line = line;
}

// odlozi token a namiesto neho vrati token zadaneho typu
static void save_token(Token* token, TokenType type)
{
    saved = *token;
    have_saved = true;
    token->type = type;
    token->text = NULL;
    token->int_value = 0;
    token->float_value = 0.0;
}

// porovna odsadenie riadku s vrchom zasobnika
// vrati 0 ak je vsetko v poriadku 1 pri lexikalnej chybe 99 pri chybe alokacie pamate
static int compare_indent(Token* token)
{
    // rovnake odsadenie
    if (line_indent == stack_top(&indents)) {
        return 0;
    }

    // vacsie odsadenie zacina blok
    if (line_indent > stack_top(&indents)) {
        if (!stack_push(&indents, line_indent)) {
            free(token->text);
            token->text = NULL;
            return 99;
        }
        save_token(token, TOKEN_INDENT);
        return 0;
    }

    // mensie odsadenie konci jeden alebo viac blokov
    int dedents = 0;
    while (stack_top(&indents) > line_indent) {
        stack_pop(&indents);
        dedents++;
    }
    if (stack_top(&indents) != line_indent) {
        fprintf(stderr, "Lexikalna chyba na riadku %d: odsadenie nesedi so ziadnym blokom\n", token->line);
        free(token->text);
        token->text = NULL;
        return 1;
    }
    pending_dedents = dedents - 1;
    save_token(token, TOKEN_DEDENT);
    return 0;
}

// na konci suboru vrati EOL a DEDENT pre vsetky otvorene bloky
static int finish_file(Token* token)
{
    // pocet otvorenych blokov
    int dedents = 0;
    while (stack_top(&indents) > 0) {
        stack_pop(&indents);
        dedents++;
    }
    stack_free(&indents);
    indents_ready = false;
    paren_depth = 0;

    // posledny riadok bez znaku konca riadku
    if (!line_start) {
        line_start = true;
        pending_dedents = dedents;
        save_token(token, TOKEN_EOL);
        return 0;
    }

    if (dedents > 0) {
        pending_dedents = dedents - 1;
        save_token(token, TOKEN_DEDENT);
    }
    return 0;
}

// horna vrstva prida INDENT a DEDENT podla odsadenia
// vrati 0 ak je vsetko v poriadku 1 pri lexikalnej chybe 99 pri chybe alokacie pamate
static int next_token(Token* token)
{
    // krok 1 dlzene DEDENT
    if (pending_dedents > 0) {
        pending_dedents--;
        simple_token(token, TOKEN_DEDENT);
        return 0;
    }

    // krok 2 odlozeny token
    if (have_saved) {
        *token = saved;
        have_saved = false;
        return 0;
    }

    // zasobnik pripravime pred prvym citanim
    if (!indents_ready) {
        if (!stack_init(&indents)) {
            return 99;
        }
        indents_ready = true;
        if (!stack_push(&indents, 0)) {
            return 99;
        }
    }

    while (true) {
        // krok 3 token zo spodnej vrstvy
        int result = read_token(token);
        if (result != 0) {
            return result;
        }

        // prazdny riadok alebo riadok iba s komentarom
        if (token->type == TOKEN_EOL && line_start) {
            continue;
        }

        // koniec riadku vo vnutri zatvoriek
        if (token->type == TOKEN_EOL && paren_depth > 0) {
            continue;
        }

        // riadok vo vnutri zatvoriek musi byt odsadeny viac ako zaciatok logickeho riadku
        if (paren_depth > 0 && first_on_line) {
            bool ok = line_indent > stack_top(&indents);
            // zatvaracia zatvorka moze byt na urovni zaciatku
            if (token->type == TOKEN_RPAREN && line_indent == stack_top(&indents)) {
                ok = true;
            }
            if (!ok) {
                fprintf(stderr, "Lexikalna chyba na riadku %d: malo odsadeny riadok v zatvorkach\n", token->line);
                free(token->text);
                token->text = NULL;
                return 1;
            }
        }

        // pocitadlo zatvoriek
        if (token->type == TOKEN_LPAREN) {
            paren_depth++;
        } else if (token->type == TOKEN_RPAREN && paren_depth > 0) {
            paren_depth--;
        }

        if (token->type == TOKEN_EOL) {
            line_start = true;
            return 0;
        }

        if (token->type == TOKEN_EOF) {
            return finish_file(token);
        }

        // krok 4 token nie je prvy na riadku
        if (!line_start) {
            return 0;
        }

        // krok 5 prvy token riadku porovname so zasobnikom
        line_start = false;
        return compare_indent(token);
    }
}

// precita zo vstupu dalsi token a ulozi ho do *token
// vrati 0 ak je vsetko v poriadku 1 pri lexikalnej chybe 99 pri chybe alokacie pamate
int get_token(Token* token)
{
    int result = next_token(token);

    // pri chybe uvolnime zasobnik
    if (result != 0 && indents_ready) {
        stack_free(&indents);
        indents_ready = false;
    }
    return result;
}
