#include "../../includes/malloc_internal.h"

/**
 * @brief Assegna un blocco libero all'utente senza partizionarlo.
 * 
 * Viene invocata quando la dimensione richiesta combacia perfettamente con il blocco 
 * libero, oppure quando lo scarto generato da un eventuale split sarebbe talmente 
 * piccolo (minore o uguale a sizeof(t_block)) da non poter formare un nuovo blocco 
 * indipendente valido.
 * 
 * @param first_free_block Puntatore alla testa della lista dei blocchi liberi.
 * @param block Il blocco da assegnare.
 * @return void* Puntatore al payload assegnato.
 */
void    *handle_perfect_fit(t_block **first_free_block, t_block *block){
    void    *final_ptr = NULL;

    remove_block_from_free_list(first_free_block, block);

    final_ptr = block->payload.data;
    set_allocated(block->size);
    return (final_ptr);
}

/**
 * @brief Aggiorna il metadato spaziale del blocco fisicamente adiacente.
 * 
 * Mantiene aggiornato il campo prev_size del vicino di destra. Questa informazione 
 * è fondamentale per garantire che la funzione free() possa eseguire il coalescing 
 * all'indietro in tempo costante O(1). La funzione verifica rigorosamente che 
 * il blocco successivo non oltrepassi il confine di memoria della zona allocata.
 */
void  try_to_update_prev_size(t_block *block, t_zone *assigned_zone){
    void    *end_zone = (void *)((char *)assigned_zone + assigned_zone->zone_size);
    size_t  block_size = get_size(block->size);

    t_block *next_block = (t_block *)((char *)block + block_size);
    if ((void *)next_block >= end_zone){
        return ;
    }

    next_block->prev_size = block_size;
}

/**
 * @brief Suddivide un blocco libero per ridurre la frammentazione interna.
 * 
 * Quando un blocco libero è significativamente più grande della memoria richiesta, 
 * viene ritagliato. La porzione eccedente viene formattata con un nuovo header 
 * (t_block) e reinserita nella lista dei blocchi liberi.
 */
void    split_block(t_block **first_free_block, t_block *free_block, t_zone *assigned_zone, size_t block_size){

    remove_block_from_free_list(first_free_block, free_block);

    size_t  free_block_size = get_size(free_block->size) - block_size;
    t_block *new_free_block = (t_block *)((char *)free_block + block_size);
    ZONE_AREA   area = get_zone(free_block->size);

    initialize_free_block(new_free_block, block_size, free_block_size, area);
    add_new_free_block(first_free_block, new_free_block);

    try_to_update_prev_size(new_free_block, assigned_zone);
}

void    initialize_block(t_block *new_block, size_t prev_size, size_t block_size, ZONE_AREA area){
    new_block->size = block_size;
    new_block->prev_size = prev_size;
    set_allocated(new_block->size);
    set_zone(new_block->size, area);
}

/**
 * @brief Valida un puntatore utente e ne recupera i metadati associati.
 * 
 * Meccanismo di sicurezza essenziale per free() e realloc(). Scansiona linearmente 
 * la zona di memoria: se il puntatore fornito non corrisponde esattamente all'inizio 
 * di un payload valido, la ricerca fallisce. Questo previene corruzioni dell'heap 
 * causate da puntatori disallineati, doppi free o memory leak fittizi.
 */
t_block    *find_block_by_ptr(t_zone *assigned_zone, void *ptr){
    t_block *current_block = (t_block *)((char *)assigned_zone + sizeof(t_zone));
    void    *start_zone = (void *)assigned_zone;
    void    *end_zone = (void *)((char *)assigned_zone + assigned_zone->zone_size);
    while ((void *)current_block > start_zone && (void *)current_block < end_zone){
        if ((void *)current_block > ptr){
            break ;
        }

        if (current_block->payload.data == ptr){
            return (current_block);
        }
        current_block = (t_block *)((char *)current_block + get_size(current_block->size));
    }

    return (NULL);
}