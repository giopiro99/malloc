#include "../includes/malloc.h"
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <assert.h>

#define ITERATIONS 500
#define CHUNK_SIZE 64

int main(void) {
    void *ptrs[ITERATIONS];

    // 1. Fase di riempimento massiccio (stress TINY/SMALL)
    // Alloca centinaia di blocchi per forzare la creazione di nuove pagine/zone
    for (int i = 0; i < ITERATIONS; i++) {
        ptrs[i] = malloc(i % 2 == 0 ? CHUNK_SIZE : 512);
        if (ptrs[i]) {
            // Scrive dati nel payload per verificare che non ci siano sovrapposizioni
            memset(ptrs[i], 'A' + (i % 26), (i % 2 == 0 ? CHUNK_SIZE : 512));
        }
    }
    show_alloc_mem();


    // 2. Fase di frammentazione (libera a singhiozzo)
    // Libera elementi alternati per creare "buchi" e testare il comportamento dei blocchi liberi
    for (int i = 0; i < ITERATIONS; i += 2) {
        free(ptrs[i]);
        ptrs[i] = NULL;
    }

    // 3. Fase mista (riallocazione dei buchi e inserimento LARGE)
    // Riempie i buchi lasciati liberi con nuove dimensioni
    for (int i = 0; i < ITERATIONS; i += 2) {
        ptrs[i] = malloc(32); // Dimensioni diverse per frammentare la linked list
        if (ptrs[i]) {
            memset(ptrs[i], 'X', 32);
        }
    }
    show_alloc_mem();


    // Inserisce un blocco LARGE nel mezzo per testare la convivenza delle zone
    void *large1 = malloc(2 * 1024 * 1024); // 2 MB
    if (large1) {
        memset(large1, 'L', 100);
    }

    // 4. Pulizia generale e rilascio ricorsivo
    for (int i = 0; i < ITERATIONS; i++) {
        if (ptrs[i]) {
            free(ptrs[i]);
        }
    }
    
    if (large1) {
        free(large1);
    }

    // Mostra lo stato finale per verificare l'assenza di residui
    show_alloc_mem();
    return (0);
}