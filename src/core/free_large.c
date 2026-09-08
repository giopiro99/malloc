#include "../../includes/malloc_internal.h"
#include <sys/mman.h>

void    try_free_large_ptr(t_zone *assigned_zone, void* ptr){
    delete_zone_from_list(&malloc_zones.large_zones, assigned_zone);
    t_block *assigned_block = (t_block *)((char *)assigned_zone + sizeof(t_zone));
    if (assigned_block->payload.data == ptr){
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
