#include <stdio.h>
#include <ctype.h>
#include <string.h>

static const char *p;              /* cursor global sobre el input */
static void skip_ws(void){ while (*p && isspace((unsigned char)*p)) p++; }

static int consume_char(char c){ skip_ws(); if (*p==c){ p++; return 1; } return 0; }
static int consume_lit(const char *lit){
    skip_ws();
    size_t n = strlen(lit);
    if (strncmp(p, lit, n)==0){ p += n; return 1; }
    return 0;
}

static int consume_alpha_alnum_string(void){
    skip_ws();
    if (*p != '"') return 0;
    p++; /* abre comilla */

    if (!isalpha((unsigned char)*p)) return 0; /* primera debe ser letra */
    p++;
    while (isalnum((unsigned char)*p)) p++;

    if (*p != '"') return 0;
    p++; /* cierra comilla */
    return 1;
}

static int consume_key_exact(const char *k){
    skip_ws();
    const char *q = p;
    if (*q != '"') return 0;
    q++;
    size_t n = strlen(k);
    if (strncmp(q, k, n)!=0) return 0;
    q += n;
    if (*q != '"') return 0;
    /* éxito: avanzamos el cursor global */
    p = q + 1;
    return 1;
}

/* Objeto: { "firstName":"VAL", "lastName":"VAL" } en ese orden */
static int dfa_object(void){
    if (!consume_char('{')) return 0;

    /* "firstName" : "VAL" */
    if (!consume_key_exact("firstName")) return 0;
    if (!consume_char(':')) return 0;
    if (!consume_alpha_alnum_string()) return 0;

    /* , "lastName" : "VAL" */
    if (!consume_char(',')) return 0;
    if (!consume_key_exact("lastName")) return 0;
    if (!consume_char(':')) return 0;
    if (!consume_alpha_alnum_string()) return 0;

    if (!consume_char('}')) return 0;
    return 1;
}

/* Arreglo de objetos: [ obj ( , obj )* ] con ≥1 elemento */
static int dfa_array_of_objects(void){
    if (!consume_char('[')) return 0;

    /* Al menos un objeto */
    if (!dfa_object()) return 0;

    /* Más objetos separados por coma */
    for(;;){
        skip_ws();
        if (consume_char(']')) return 1;       /* fin del arreglo */
        if (!consume_char(',')) return 0;      /* si no es ']' debe venir ',' */
        if (!dfa_object()) return 0;
    }
}

static int dfa_document(void){
    if (!consume_char('{')) return 0;

    if (!consume_key_exact("employees")) return 0;
    if (!consume_char(':')) return 0;
    if (!dfa_array_of_objects()) return 0;

    if (!consume_char('}')) return 0;

    /* no debe sobrar nada excepto espacios */
    skip_ws();
    return *p == '\0';
}

int main(void){
    /* leer stdin completo a un buffer */
    static char buf[1<<20]; /* 1 MB */
    size_t n = fread(buf, 1, sizeof(buf)-1, stdin);
    buf[n] = '\0';
    p = buf;

    int ok = dfa_document();
    if (ok){
        puts("VALIDO");
        return 0;
    }else{
        puts("INVALIDO");
        return 1;
    }
}