#include "../includes/malloc.h"
#include <stdlib.h>

static inline void init_ptr(char *p1, char *p2, char *p3, char *p4, char *p5, int size){
    for(int i = 0; i < size; i++){
        p1[i] = 'a'; p2[i] = 'b'; p3[i] = 'c'; p4[i] = 'd'; p5[i] = 'e';
    }
    p1[size - 1] = '\0'; p2[size - 1] = '\0'; p3[size - 1] = '\0';
    p4[size - 1] = '\0'; p5[size - 1] = '\0';
}

int main() {
    size_t tiny_size = 32;
    char *t1 = malloc(tiny_size); char *t2 = malloc(tiny_size);
    char *t3 = malloc(tiny_size); char *t4 = malloc(tiny_size);
    char *t5 = malloc(tiny_size);
    init_ptr(t1, t2, t3, t4, t5, tiny_size);

    size_t small_size = 230;
    char *s1 = malloc(small_size); char *s2 = malloc(small_size);
    char *s3 = malloc(small_size); char *s4 = malloc(small_size);
    char *s5 = malloc(small_size);
    init_ptr(s1, s2, s3, s4, s5, small_size);

    size_t large_size = 20000;
    char *l1 = malloc(large_size); char *l2 = malloc(large_size);
    char *l3 = malloc(large_size); char *l4 = malloc(large_size);
    char *l5 = malloc(large_size);
    init_ptr(l1, l2, l3, l4, l5, large_size);

    show_alloc_mem();

    free(t1); free(t2); free(t3); free(t4); free(t5);
    show_alloc_mem();

    free(s1); free(s2); free(s3); free(s4); free(s5);
    show_alloc_mem();

    free(l1); free(l2); free(l3); free(l4); free(l5);
    show_alloc_mem();

    return 0;
}