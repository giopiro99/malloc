#include "../includes/malloc.h"
#include "../includes/malloc_internal.h"
#include <stdlib.h>

int main(){
    char *c = malloc(10);

    //test di doppio free
    show_alloc_mem();
    free(c);
    free(c);

    //test di free su NULL
    free(NULL);
    
    //realloc con ptr NULL = malloc(size)
    c = realloc(NULL, 300);
    show_alloc_mem();

    // realloc ma rimanendo nella stessa zona
    c = realloc(c, 400);
    show_alloc_mem();

    //realloc con resize del ptr, mostra che il blocco viene diminuito e cambia zona
    c = realloc(c, 2);
    show_alloc_mem();

    // realloc ma rimanendo nella stessa zona
    c = realloc(c, 60);
    show_alloc_mem();

    //realloc con resize del ptr, mostra che il blocco viene aumentato
    c = realloc(c, 300000);
    show_alloc_mem();

    //allargo ma rimanendo in large
    c = realloc(c, 500000);
    show_alloc_mem();

    //passo a free un puntatore valido ma spostato
    free((c + 4));

    //realloc con size = 0: equivale a free
    c = realloc(c, 0);
    show_alloc_mem();

    //malloc con SIZE_MAX fallisce
    c = malloc(__SIZE_MAX__);
    show_alloc_mem();

    //malloc con SIZE_MAX - sizeof(t_block) - 1 funziona(fallisce mmap ma la chiamata viene fatta)
    c = malloc(__SIZE_MAX__ - sizeof(t_block) - sizeof(t_zone) - 1);
    show_alloc_mem();
    free(c);

    // alloco un ptr di size 0 come malloc di sistema
    c = malloc(0);
    show_alloc_mem();

    //anche se ptr e' grande 0, il realloc con size 0 funziona come free
    c = realloc(c, 0);
    show_alloc_mem();
}