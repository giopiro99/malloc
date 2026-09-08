#include "../../includes/malloc_internal.h"
#include <errno.h>
#include <sys/mman.h>

/**
 * @brief Richiede una nuova pagina di memoria al kernel tramite mmap.
 * 
 * Inizializza la nuova area formattandola con un'intestazione di zona (t_zone). 
 * Successivamente, ritaglia il blocco richiesto dall'utente all'inizio della 
 * zona e trasforma tutto lo spazio rimanente in un unico grande blocco libero.
 * 
 * @param head_zone Puntatore al primo elemento della lista di zone (TINY o SMALL).
 * @param first_free_block Puntatore al primo blocco libero della categoria corrispondente.
 * @param block_size Dimensione del blocco richiesto (già allineata e comprensiva di header).
 * @param area Categoria della zona (TINY o SMALL).
 * @return void* Puntatore al payload allocato, o NULL in caso di errore mmap.
 */
static inline void    *request_new_page(t_zone **head_zone, t_block **first_free_block, size_t block_size, ZONE_AREA area){
    
    DEBUG_LOG_STR("richiesta di una nuova pagina di memoria in corso\n");

    void    *final_ptr = NULL;
    size_t  zone_size = area == TINY ? malloc_zones.tiny_mmap_pages_size : malloc_zones.small_mmap_pages_size;

    final_ptr = mmap(NULL, zone_size, PROT_READ | PROT_WRITE,  MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);

    if (final_ptr == MAP_FAILED){
        DEBUG_LOG_STR("errore in mmap per zona tiny/small:\nblocco richiesto=");
        DEBUG_LOG_NBR(block_size);
        errno = ENOMEM;
        perror("mmap");
        return (NULL);
    }

    t_zone  *new_zone = (t_zone *)final_ptr;
    initialize_zone(head_zone, new_zone, area, zone_size);

    t_block *new_block = (t_block *)((char *)new_zone + sizeof(t_zone));
    initialize_block(new_block, 0, block_size, area);

    t_block *new_free_block = (t_block *)((char *)new_block + block_size);
    size_t  new_free_block_size = zone_size - block_size - sizeof(t_zone);
    initialize_free_block(new_free_block, block_size, new_free_block_size, area);
    add_new_free_block(first_free_block, new_free_block);

    new_zone->allocated_blocks++;
    final_ptr = new_block->payload.data;

    return final_ptr;
}

/**
 * @brief Cerca un blocco libero adeguato usando l'algoritmo First-Fit.
 * 
 * Scorre la doubly-linked list dei blocchi liberi. Appena trova un blocco 
 * sufficientemente grande, interrompe la ricerca (O(N) nel caso peggiore).
 * Se il blocco trovato è molto più grande del necessario, lo divide (split) 
 * per minimizzare la frammentazione interna.
 * 
 * @return void* Puntatore al payload del blocco trovato, oppure invoca request_new_page se fallisce.
 */
void    *request_generic_memory(t_zone **head_zone, t_block **first_free_block, size_t block_size,  ZONE_AREA area){
    
    void    *final_ptr = NULL;
    t_block *free_block = (*first_free_block);
    t_zone  *assigned_zone = NULL;
    size_t  current_size = 0;

    while (free_block != NULL && final_ptr == NULL){
        current_size = get_size(free_block->size);
        if (current_size >= block_size){
            assigned_zone = get_zone_from_block(head_zone, free_block);
            assigned_zone->allocated_blocks++;
            /* ANTI-FRAMMENTAZIONE: 
             * Se lo scarto generato dallo split è inferiore o uguale alla grandezza 
             * di un header (sizeof(t_block)), non dividiamo il blocco. 
             * Creeremmo un "splinter" (un frammento morto) inutilizzabile.
             * In questo caso, assegniamo l'intero blocco all'utente (frammentazione interna). */
            if (current_size - block_size <= sizeof(t_block)){
                final_ptr = handle_perfect_fit(first_free_block, free_block);
            }
            else{
                split_block(first_free_block, free_block, assigned_zone, block_size);
                initialize_block(free_block, free_block->prev_size, block_size, area);
                final_ptr = free_block->payload.data;
            }
        }
        else if (current_size == block_size){
            final_ptr = handle_perfect_fit(first_free_block, free_block);
        }
        else{
            free_block = free_block->payload.free_pointers.next;
        }
    }

    if (final_ptr == NULL){
        final_ptr = request_new_page(head_zone, first_free_block, block_size, area);
    }

    return (final_ptr);
}