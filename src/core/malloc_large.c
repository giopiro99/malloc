#include "../../includes/malloc_internal.h"
#include <sys/mman.h>
#include <errno.h>

/**
 * @brief Alloca direttamente un'area di memoria LARGE tramite mmap.
 * 
 * A differenza delle zone TINY e SMALL, le allocazioni LARGE non usano pre-allocazione 
 * né liste di blocchi liberi. Ogni blocco LARGE corrisponde a una mappatura indipendente 
 * a livello di sistema operativo, la cui dimensione totale è calcolata per ospitare 
 * i metadati (t_zone + t_block) e il payload, arrotondata alla pagina di sistema più vicina.
 * 
 * @param block_size Dimensione del blocco richiesto (allineata a 16 byte e comprensiva di header).
 * @return void* Puntatore al payload allocato, o NULL in caso di errore mmap.
 */
void    *alloc_large_area(size_t block_size){

    size_t total_required = block_size + sizeof(t_zone);
    size_t aligned_page_size = ALIGN_PAGES(total_required, malloc_zones.system_pages_size);

    void *ptr = mmap(NULL, aligned_page_size, PROT_READ | PROT_WRITE, MAP_ANONYMOUS | MAP_PRIVATE, -1, 0);
    if (ptr == MAP_FAILED){
        DEBUG_LOG_STR("DEBUG: mmap fallita dentro alloc_large_area\n");
        errno = ENOMEM;
        return (NULL);
    }

    t_zone  *new_large_zone = (t_zone *)ptr;
    initialize_zone(&malloc_zones.large_zones, new_large_zone, LARGE, aligned_page_size);

    /* Il metadata del blocco (t_block) viene posizionato immediatamente 
     * dopo l'header di zona (t_zone). Il cast a (char *) è necessario per 
     * vincolare l'aritmetica dei puntatori al singolo byte. */
    t_block *new_large_block = (t_block *)((char *)ptr + sizeof(t_zone));
    initialize_block(new_large_block, 0, block_size, LARGE);
    
    new_large_zone->allocated_blocks++;
    // Restituisce l'indirizzo della memoria usabile, nascondendo i metadati all'utente
    ptr = new_large_block->payload.data;
    return (ptr);
}