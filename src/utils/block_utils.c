#include "../../includes/malloc_internal.h"

void    *handle_perfect_fit(t_block **first_free_block, t_block *block){
    void    *final_ptr = NULL;

    remove_block_from_free_list(first_free_block, block);

    final_ptr = block->payload.data;
    set_allocated(block->size);
    return (final_ptr);
}

void  try_to_update_prev_size(t_block *block, t_zone *assigned_zone){
    void    *end_zone = (void *)((char *)assigned_zone + assigned_zone->zone_size);
    size_t  block_size = get_size(block->size);

    t_block *next_block = (t_block *)((char *)block + block_size);
    if ((void *)next_block >= end_zone){
        return ;
    }

    next_block->prev_size = block_size;
}

void    split_block(t_block **first_free_block, t_block *free_block, t_zone *assigned_zone, size_t block_size){

    remove_block_from_free_list(first_free_block, free_block);

    size_t  free_block_size = get_size(free_block->size) - block_size;
    t_block *new_free_block = (t_block *)((char *)free_block + block_size);
    ZONE_AREA   area = get_zone(free_block->size);

    initialize_free_block(new_free_block, block_size, free_block_size, area);
    add_new_free_block(first_free_block, new_free_block);

    //devo aggiornare il prev size del blocco successivo a quello che e' diventato libero
    try_to_update_prev_size(new_free_block, assigned_zone);
}

void    initialize_block(t_block *new_block, size_t prev_size, size_t block_size, ZONE_AREA area){
    new_block->size = block_size;
    new_block->prev_size = prev_size;
    set_allocated(new_block->size);
    set_zone(new_block->size, area);
}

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