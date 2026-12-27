#include "../../includes/malloc_internal.h"
#include <sys/mman.h>

/**
 * @brief Smantella un'intera zona restituendo la memoria al sistema operativo.
 * 
 * Viene invocata quando una pagina TINY o SMALL non contiene più blocchi allocati.
 * Prima di invocare munmap, scansiona l'intera zona per rimuovere in modo pulito 
 * tutti i blocchi liberi in essa contenuti dalle doubly-linked list globali, 
 * prevenendo dangling pointers.
 * 
 * @param first_free_blocks Puntatore alla testa della free-list interessata.
 * @param assigned_zone Puntatore alla zona da smantellare.
 * @param end_zone Indirizzo di fine zona usato come limite per la scansione.
 */
static inline void  remove_all_free_blocks_and_delete_zone(t_block **first_free_blocks, t_zone *assigned_zone, void *end_zone){
    t_block *current_block = (t_block *)((char *)assigned_zone + sizeof(t_zone));
    t_zone  **head_zone =  assigned_zone->zone_area == TINY ? &malloc_zones.tiny_zones : &malloc_zones.small_zones;

    while ((void *)current_block < end_zone){
        size_t  current_block_size = get_size(current_block->size);
        if (is_free(current_block->size)){
            remove_block_from_free_list(first_free_blocks, current_block);
        }
        current_block = (t_block *)((char *)current_block + current_block_size);
    }
    delete_zone_from_list(head_zone, assigned_zone);
    return_memory_to_kernel(assigned_zone);
    return ;
}

/**
 * @brief Esegue il coalescing in avanti (Forward Merge).
 * 
 * Verifica se il blocco fisicamente adiacente a destra è libero. In caso 
 * affermativo, lo rimuove dalla free-list e ne ingloba la dimensione, 
 * fondendo i due blocchi in uno solo per ridurre la frammentazione esterna.
 */
static inline void  try_to_merge_right_block(t_block **first_free_blocks, t_block *assigned_block, void *end_zone){
    t_block *next_block = (t_block *)((char *)assigned_block + get_size(assigned_block->size));
    if ((void *)next_block >= end_zone){
        return ;
    }

    if (!is_free(next_block->size)){
        return ;
    }

    remove_block_from_free_list(first_free_blocks, next_block);
    assigned_block->size = get_size(assigned_block->size) + get_size(next_block->size);
}

/**
 * @brief Esegue il coalescing all'indietro (Backward Merge).
 * 
 * Sfrutta il campo `prev_size` per localizzare il blocco fisicamente adiacente 
 * a sinistra in tempo costante O(1). Se è libero, lo estrae dalla free-list, 
 * sposta il puntatore principale all'indietro e somma le dimensioni.
 * 
 * @return void* Puntatore al nuovo blocco fuso (o al blocco originale se la fusione fallisce).
 */
static inline void  *try_to_merge_left_block(t_block **first_free_blocks, t_block *assigned_block, void *start_zone){
    if (assigned_block->prev_size == 0){
        return assigned_block;
    }

    t_block *prev_block = (t_block *)((char *)assigned_block - assigned_block->prev_size);

    if ((void *)assigned_block <= start_zone || (void *)prev_block <= start_zone){
        return (assigned_block);
    }

    if (!is_free(prev_block->size)){
        return (assigned_block);
    }

    remove_block_from_free_list(first_free_blocks, prev_block);
    size_t  new_size = get_size(assigned_block->size) + get_size(prev_block->size);
    assigned_block = prev_block;
    assigned_block->size = new_size;
    return assigned_block ;
}

/**
 * @brief Dealloca un blocco generico (TINY o SMALL) e tenta la deframmentazione.
 * 
 * Algoritmo principale di deallocazione:
 * 1. Decrementa il contatore delle allocazioni attive della zona.
 * 2. Se la zona è completamente vuota, la restituisce al kernel (munmap).
 * 3. Altrimenti, tenta di fondere il blocco appena liberato con i suoi vicini 
 *    destro e sinistro (coalescing) per creare il blocco libero più grande possibile.
 * 4. Aggiorna i metadati e inserisce il blocco risultante nella free-list globale.
 * 
 * @param assigned_zone Puntatore alla zona contenente il blocco.
 * @param ptr Puntatore al payload da liberare fornito dall'utente.
 */
void    try_free_generic_memory(t_zone *assigned_zone, void *ptr){

    t_block **first_free_blocks =  assigned_zone->zone_area == TINY ? &malloc_zones.first_tiny_block_free : &malloc_zones.first_small_block_free;
    t_block *assigned_block = find_block_by_ptr(assigned_zone, ptr);
    t_block *next_block = NULL;
    void    *end_zone = ((char *)assigned_zone + assigned_zone->zone_size);
    
    if (assigned_block == NULL){
        DEBUG_LOG_STR("blocco da eliminare non trovato, indirizzo ptr=");
        DEBUG_LOG_HEX(ptr);
        DEBUG_LOG_STR("\n");
        DEBUG_LOG_STR("indirizzo zona=");
        DEBUG_LOG_HEX(assigned_zone);
        return;
    }

    // Doppio free: va fermato prima di toccare il contatore, altrimenti la zona 
    // potrebbe essere smantellata con blocchi ancora in uso
    if (is_free(assigned_block->size)){
        DEBUG_LOG_STR("doppio free rilevato, indirizzo ptr=");
        DEBUG_LOG_HEX(ptr);
        DEBUG_LOG_STR("\n");
        return ;
    }

    assigned_zone->allocated_blocks--;
    if (assigned_zone->allocated_blocks == 0){
        remove_all_free_blocks_and_delete_zone(first_free_blocks, assigned_zone, end_zone);
        return ;
    }

    try_to_merge_right_block(first_free_blocks, assigned_block, end_zone);

    assigned_block = try_to_merge_left_block(first_free_blocks, assigned_block, (void *)assigned_zone);

    next_block = (t_block *)((char *)assigned_block + get_size(assigned_block->size));
    if ((void *)next_block < end_zone){
        next_block->prev_size = get_size(assigned_block->size);
    }

    set_free(assigned_block->size);
    set_zone(assigned_block->size, assigned_zone->zone_area);
    add_new_free_block(first_free_blocks, assigned_block);
}