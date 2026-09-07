#include "../includes/malloc_internal.h"
#include <pthread.h>

void    free(void *ptr){

    pthread_mutex_lock(&malloc_zones.mutex);
    if (ptr == NULL){
        pthread_mutex_unlock(&malloc_zones.mutex);
        return ;
    }

    t_zone  *assigned_area = find_zone_by_ptr(ptr);
    if (assigned_area == NULL){
        pthread_mutex_unlock(&malloc_zones.mutex);
        return ;
    }

    if (assigned_area->zone_area == LARGE){
        try_free_large_ptr(assigned_area, ptr);
    }
    else{
        try_free_generic_memory(assigned_area, ptr);
    }

    pthread_mutex_unlock(&malloc_zones.mutex);
    return ;
}