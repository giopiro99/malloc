#include "../../includes/malloc_internal.h"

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

void    initialize_free_block(t_block *new_free_block, size_t prev_size, size_t free_block_size, ZONE_AREA area){
    new_free_block->prev_size = prev_size;
    new_free_block->size = free_block_size;
    set_free(new_free_block->size);
    set_zone(new_free_block->size, area);
}

