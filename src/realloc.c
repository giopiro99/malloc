#include <string.h>
#include "../includes/malloc_internal.h"
#include "../includes/malloc.h"

static inline bool  is_edge_case(void **ptr, size_t size){
    if (ptr != NULL && size == 0){

        DEBUG_LOG_STR("realloc chiamata con ptr valido e size == 0, LIBERO ptr\n");
        free(*ptr);
        *ptr = NULL;
        return (true);
    }

    if (ptr == NULL){
        DEBUG_LOG_STR("realloc chiamata con ptr NULL alloco SIZE\n");
        *ptr = malloc(size);
        return (true);
    }
    return (false);
}

static inline void *handle_base_case(void **old_ptr, size_t size, size_t size_to_copy){
    pthread_mutex_unlock(&malloc_zones.mutex);
    void *final_ptr = malloc(size);
    if (!final_ptr){
        return (NULL);
    }

    memcpy(final_ptr, *old_ptr, size_to_copy);
    free(*old_ptr);
    return (final_ptr);
}

static inline void  merge_next_block(t_block **first_free_block, t_block *assigned_block, t_block *free_block, 
    void *end_zone, size_t new_size){

    t_block     *next_block = (t_block *)((char *)free_block + get_size(free_block->size));
    if ((void *)next_block < end_zone){
        next_block->prev_size = new_size;
    }

    remove_block_from_free_list(first_free_block, free_block);
    assigned_block->size = new_size;
}

static inline void  split_next_block(t_block **first_free_block, t_zone *assigned_zone, t_block *assigned_block,
    t_block *next_block, size_t sum_size, size_t required_size, ZONE_AREA area){
    remove_block_from_free_list(first_free_block, next_block);

    size_t  remaining_size = sum_size - required_size;
    t_block *new_free_block = (t_block *)((char *)assigned_block + required_size);
    initialize_free_block(new_free_block, required_size, remaining_size, area);
    add_new_free_block(first_free_block, new_free_block);
    try_to_update_prev_size(new_free_block, assigned_zone);
}

static inline bool  try_expand(t_zone *assigned_zone, t_block *assigned_block, size_t size){
    if (assigned_zone->zone_area == LARGE) {
        return (false);
    }

    size_t  required_size = ALIGN_16(size + sizeof(t_block));
    size_t  assigned_block_size = get_size(assigned_block->size);
    t_block *next_block = (t_block *)((char *)assigned_block + assigned_block_size);
    void    *end_zone = (void *)((char *)assigned_zone + assigned_zone->zone_size);
    ZONE_AREA   area = assigned_zone->zone_area == TINY ? TINY : SMALL;

    if ((void *)next_block < end_zone && is_free(next_block->size)){
        size_t  next_block_size = get_size(next_block->size);
        size_t  sum_size = assigned_block_size + next_block_size;
        t_block **first_free_block = assigned_zone->zone_area == TINY ? &malloc_zones.first_tiny_block_free : &malloc_zones.first_small_block_free;
        if (sum_size >= required_size){
            if (sum_size - required_size > sizeof(t_block)){
                // qua devo splittare e prendere solo i byte che mi servono
                split_next_block(first_free_block, assigned_zone, assigned_block, next_block, sum_size, required_size, area);
                assigned_block->size = required_size;
                set_allocated(assigned_block->size);
                set_zone(assigned_block->size, area);
                return (true);
            }
            else{
                merge_next_block(first_free_block, assigned_block, next_block, end_zone, sum_size);
                set_allocated(assigned_block->size);
                set_zone(assigned_block->size, area);
                return (true);
            }
        }
    }
    return (false);
}

static inline ZONE_AREA  get_area_from_size(size_t size){
    if (is_tiny_area(size)) return TINY;

    if (is_small_area(size)) return SMALL;

    return (LARGE);
}

static inline void  reduce_ptr(void **ptr, t_zone *assigned_zone, t_block *assigned_block, size_t old_user_size, size_t new_size){
    ZONE_AREA new_area = get_area_from_size(new_size);
    ZONE_AREA old_area = get_area_from_size(old_user_size);

    if (new_area == old_area){
        size_t  required_old_size = ALIGN_16(old_user_size + sizeof(t_block));
        size_t  required_new_size = ALIGN_16(new_size + sizeof(t_block));
        if (required_old_size - required_new_size <= sizeof(t_block)){
            return ;
        }

        initialize_block(assigned_block, assigned_block->prev_size, new_size, new_area);

        t_block *new_free_block = (t_block *)((char *)assigned_block + required_new_size);
        void    *end_zone = (void *)((char *)assigned_zone + assigned_zone->zone_size);
        
        if ((void *)new_free_block < end_zone){
            t_block **first_free_block = new_area == TINY ? &malloc_zones.first_tiny_block_free : &malloc_zones.first_small_block_free;
            size_t  new_free_block_size = required_old_size - required_new_size - sizeof(t_block);
            initialize_free_block(new_free_block, required_new_size, new_free_block_size, new_area); 
            add_new_free_block(first_free_block, new_free_block);
        }
    }
    else{
        pthread_mutex_unlock(&malloc_zones.mutex);
        void    *new_ptr = malloc(new_size);
        if (!new_ptr){
            return ;
        }
        memcpy(new_ptr, *ptr, new_size);
        free(*ptr);
        *ptr = new_ptr;
    }
}

void    *realloc(void *ptr, size_t size){
    
    if (is_edge_case(&ptr, size)){
        return (ptr);
    }

    pthread_mutex_lock(&malloc_zones.mutex);

    t_zone  *assigned_zone = find_zone_by_ptr(ptr);
    if (assigned_zone == NULL){
        pthread_mutex_unlock(&malloc_zones.mutex);
        return (NULL);
    }

    t_block *assigned_block = find_block_by_ptr(assigned_zone, ptr);
    if (assigned_block == NULL){
        pthread_mutex_unlock(&malloc_zones.mutex);
        return (NULL);
    }

    size_t  old_user_size = get_size(assigned_block->size) - sizeof(t_block);
    if (size <= old_user_size){
        reduce_ptr(&ptr, assigned_zone, assigned_block, old_user_size, size);
        return (ptr);
    }

    void    *final_ptr = NULL;

    if (try_expand(assigned_zone, assigned_block, size)){
        final_ptr = ptr;
        pthread_mutex_unlock(&malloc_zones.mutex);
    }
    else{
        final_ptr = handle_base_case(&ptr, size, old_user_size);
    }

    return (final_ptr);
}