#include "../../includes/malloc_internal.h"
#include <sys/mman.h>

/**
 * @brief Dealloca un'intera pagina di memoria LARGE e la restituisce al sistema.
 * 
 * A differenza delle zone TINY e SMALL, ogni allocazione LARGE corrisponde a una 
 * mappatura mmap indipendente. La funzione verifica che il puntatore fornito 
 * corrisponda esattamente all'inizio del payload. In caso affermativo, scollega 
 * la zona dalla lista globale e invoca return_memory_to_kernel() per lo smantellamento.
 * 
 * @param assigned_zone Puntatore all'intestazione (t_zone) della pagina da liberare.
 * @param ptr Puntatore al payload passato dall'utente tramite free().
 */
void    try_free_large_ptr(t_zone *assigned_zone, void* ptr){
    t_block *assigned_block = (t_block *)((char *)assigned_zone + sizeof(t_zone));
    if (assigned_block->payload.data == ptr){
        delete_zone_from_list(&malloc_zones.large_zones, assigned_zone);
        return_memory_to_kernel(assigned_zone);
    }
    else{
        DEBUG_LOG_STR("puntatore a payload errato indirizzo ptr=");
        DEBUG_LOG_HEX(ptr);
        DEBUG_LOG_STR("\n");
        DEBUG_LOG_STR("indirizzo payload=");
        DEBUG_LOG_HEX(assigned_block->payload.data);
        DEBUG_LOG_STR("\n");
    }
}
