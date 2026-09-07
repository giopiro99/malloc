#include "../../includes/malloc_internal.h"

t_zone  *find_zone_by_ptr(void *ptr){

    t_zone  *large_zone = malloc_zones.large_zones;
    t_zone  *small_zone = malloc_zones.small_zones;
    t_zone  *tiny_zone = malloc_zones.tiny_zones;

    while (large_zone != NULL){
        void    *start_zone = (void *)large_zone;
        void    *end_zone   = (void *)((char *)large_zone + large_zone->zone_size);
        if (ptr > start_zone && ptr < end_zone){
            return (large_zone);
        }
        large_zone = large_zone->next_zone;
    }

    while (small_zone != NULL){
        void    *start_zone = (void *)small_zone;
        void    *end_zone   = (void *)((char *)small_zone + small_zone->zone_size);
        if (ptr > start_zone && ptr < end_zone){
            return (small_zone);
        }
        small_zone = small_zone->next_zone;
    }

    while (tiny_zone != NULL){
        void    *start_zone = (void *)tiny_zone;
        void    *end_zone   = (void *)((char *)tiny_zone + tiny_zone->zone_size);
        if (ptr > start_zone && ptr < end_zone){
            return (tiny_zone);
        }
        tiny_zone = tiny_zone->next_zone;
    }

    return (NULL);
}

t_zone  *get_zone_from_block(t_zone **head_zone, t_block *block){
    t_zone  *current_zone = (*head_zone);

    while (current_zone != NULL)
    {
        //siccome quando chiediamo al kernel della memoria, non ci assicura di darci zone adiacenti,
        //non possiamo semplicemente usare current_zone->next come limite.
        //dobbiamo calcolare la fine della zona e chiedere se il nostro indirizzo cade all interno di questi confini
        void    *end_zone = ((char *)current_zone + current_zone->zone_size);
        if ((void *)block > (void *)current_zone && (void *)block < end_zone){
            return (current_zone);
        }

        current_zone = current_zone->next_zone;
    }
    return (NULL);
}

void    delete_zone_from_list(t_zone **head_zone, t_zone *zone_to_delete){
    t_zone  *current_zone = (*head_zone);
    t_zone  *prev_zone = NULL;

    while (current_zone != NULL && current_zone != zone_to_delete){
        prev_zone = current_zone;
        current_zone = current_zone->next_zone;
    }

    if (!current_zone){
        return ;
    }

    if (prev_zone){
        prev_zone->next_zone = current_zone->next_zone;
    }
    else{
        (*head_zone) = current_zone->next_zone;
    }
}

static inline void    add_new_zone(t_zone **head_zone, t_zone *new_zone){
    if (*head_zone == NULL)
    {
        (*head_zone) = new_zone;
    }else {
        t_zone *old_first = (*head_zone);
        new_zone->next_zone = old_first;
        (*head_zone) = new_zone;
    }
}

void    initialize_zone(t_zone **head_zone, t_zone *new_zone, ZONE_AREA area, size_t zone_size){
    add_new_zone(head_zone, new_zone);
    new_zone->zone_area = area;
    new_zone->zone_size = zone_size;
}