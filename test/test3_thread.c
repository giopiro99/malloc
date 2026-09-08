#include "../includes/malloc.h"
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <stdio.h>

#define NUM_THREADS 3
#define ITERATIONS 20

void *thread_func(void *arg) {
    (void)arg;
    void *ptrs[ITERATIONS];

    for (int i = 0; i < ITERATIONS; i++) {
        size_t size = (i % 3 == 0) ? 15 : (i % 3 == 1) ? 250 : 15000;
        ptrs[i] = malloc(size);
        if (ptrs[i]) {
            memset(ptrs[i], 'T', size);
        }
    }

    for (int i = 0; i < ITERATIONS; i++) {
        if (ptrs[i]) {
            if (i % 2 == 0) {
                ptrs[i] = realloc(ptrs[i], 50);
                if (ptrs[i]) {
                    memset(ptrs[i], 'R', 50);
                }
            }
        }
    }
    show_alloc_mem();


    for (int i = 0; i < ITERATIONS; i++) {
        if (ptrs[i]) {
            free(ptrs[i]);
        }
    }

    return NULL;
}

int main(void) {
    pthread_t threads[NUM_THREADS];

    for (int i = 0; i < NUM_THREADS; i++) {
        if (pthread_create(&threads[i], NULL, thread_func, NULL) != 0) {
            perror("pthread_create failed");
            return 1;
        }
    }

    for (int i = 0; i < NUM_THREADS; i++) {
        pthread_join(threads[i], NULL);
    }

    show_alloc_mem();
    return 0;
}