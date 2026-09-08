#include "../../includes/malloc_internal.h"

/**
 * @brief Rimuove un blocco dalla lista dei blocchi liberi in tempo costante O(1).
 * 
 * Sfruttando i puntatori `next` e `back` immagazzinati nel payload del blocco stesso[cite: 1], 
 * la funzione ricollega i nodi adiacenti isolando il blocco corrente. Se il blocco 
 * da rimuovere è la testa della lista, aggiorna il puntatore principale[cite: 1].
 * 
 * @param first_free_block Puntatore alla testa della free-list della zona (TINY o SMALL).
 * @param block Il blocco da estrarre dalla lista.
 */
void    remove_block_from_free_list(t_block **first_free_block, t_block *block){
    t_block *prev_free_block = block->payload.free_pointers.back;
    t_block *next_free_block = block->payload.free_pointers.next;

    if (prev_free_block){
        prev_free_block->payload.free_pointers.next = next_free_block;
    }
    else{
        (*first_free_block) = next_free_block;
    }

    if(next_free_block){
        next_free_block->payload.free_pointers.back = prev_free_block;
    }
}

/**
 * @brief Inserisce un nuovo blocco libero in testa alla free-list (politica LIFO).
 * 
 * L'inserimento in testa garantisce una complessità O(1). I blocchi liberati 
 * più di recente saranno i primi ad essere valutati per le successive allocazioni, 
 * sfruttando il principio di località temporale della cache della CPU.
 * 
 * @param first_free_block Puntatore alla testa della free-list.
 * @param new_free_block Il nuovo blocco da inserire.
 */
void    add_new_free_block(t_block **first_free_block, t_block *new_free_block){    
    if ((*first_free_block) == NULL){
        (*first_free_block) = new_free_block;
        (*first_free_block)->payload.free_pointers.next = NULL;
        (*first_free_block)->payload.free_pointers.back = NULL;
    }
    else{
        t_block *old_first = (*first_free_block);
        old_first->payload.free_pointers.back = new_free_block;
        new_free_block->payload.free_pointers.next = old_first;
        new_free_block->payload.free_pointers.back = NULL;
        (*first_free_block) = new_free_block;
    }
}

/**
 * @brief Inizializza i metadati di un blocco appena contrassegnato come libero.
 * 
 * Imposta le dimensioni e applica le maschere bit a bit per azzerare il flag 
 * di allocazione (set_free) e codificare la corretta area di appartenenza 
 * (set_zone) nei bit meno significativi[cite: 1].
 * 
 * @param new_free_block Puntatore all'header del blocco da formattare.
 * @param prev_size Dimensione del blocco fisicamente precedente.
 * @param free_block_size Dimensione totale del nuovo blocco libero (header incluso).
 * @param area La categoria della zona (TINY, SMALL).
 */
void    initialize_free_block(t_block *new_free_block, size_t prev_size, size_t free_block_size, ZONE_AREA area){
    new_free_block->prev_size = prev_size;
    new_free_block->size = free_block_size;
    set_free(new_free_block->size);
    set_zone(new_free_block->size, area);
}

