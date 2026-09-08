#include <string.h>
#include "../includes/malloc_internal.h"
#include "../includes/malloc.h"

/**
 * @brief Gestisce i comportamenti definiti dallo standard POSIX per edge cases.
 * 
 * Se size è 0, realloc si comporta come free().
 * Se ptr è NULL, realloc si comporta come malloc().
 */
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

/**
 * @brief Fallback standard: alloca, copia e libera (Out-of-place realloc).
 * 
 * Viene invocata quando l'espansione in-place fallisce.
 * Sblocca preventivamente il mutex prima di chiamare malloc() per 
 * evitare un deadlock, poiché malloc tenterà a sua volta di acquisire lo stesso lock.
 */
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

/**
 * @brief Assorbe un frammento del blocco libero adiacente durante un'espansione.
 * 
 * Se lo spazio del blocco libero adiacente è maggiore del necessario, viene 
 * diviso (split)[cite: 1]. La parte necessaria viene annessa al blocco corrente, 
 * mentre il residuo viene riformattato come nuovo blocco libero e reinserito 
 * nella free-list globale[cite: 1].
 */
static inline void  split_next_block(t_block **first_free_block, t_zone *assigned_zone, t_block *assigned_block,
    t_block *next_block, size_t sum_size, size_t required_size, ZONE_AREA area){
    remove_block_from_free_list(first_free_block, next_block);

    size_t  remaining_size = sum_size - required_size;
    t_block *new_free_block = (t_block *)((char *)assigned_block + required_size);
    initialize_free_block(new_free_block, required_size, remaining_size, area);
    add_new_free_block(first_free_block, new_free_block);
    try_to_update_prev_size(new_free_block, assigned_zone);
}

/**
 * @brief Tenta di espandere il blocco fondendolo con lo spazio libero adiacente.
 * 
 * Core optimization: controlla se il blocco fisicamente successivo è libero e 
 * ha abbastanza spazio per soddisfare la nuova dimensione[cite: 1]. Questo evita 
 * le costose chiamate di sistema (mmap) e le copie lineari di memoria (memcpy).
 * L'ottimizzazione è disabilitata per le zone LARGE[cite: 1], che per design 
 * richiedono sempre riallocazioni dedicate.
 * 
 * @return true se l'espansione in-place ha avuto successo, false altrimenti.
 */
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

/**
 * @brief Riduce le dimensioni di un blocco precedentemente allocato.
 * 
 * Se la nuova dimensione appartiene a una categoria inferiore (es. da SMALL a TINY), 
 * il blocco viene riallocato completamente altrove per rispettare i vincoli di zona[cite: 1].
 * Se rimane nella stessa categoria, il blocco viene ridimensionato sul posto e 
 * lo spazio in eccesso in coda viene convertito in un nuovo blocco libero[cite: 1], 
 * riducendo la frammentazione interna.
 */
static inline void  reduce_ptr(void **ptr, t_zone *assigned_zone, t_block *assigned_block, size_t old_user_size, size_t new_size){
    ZONE_AREA new_area = get_zone_from_size(new_size);
    ZONE_AREA old_area = get_zone_from_size(old_user_size);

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

/**
 * @brief Rialloca un blocco di memoria, ottimizzando le operazioni in-place quando possibile.
 * 
 * Il flusso architetturale gestisce prima i casi limite (size 0 o ptr NULL). 
 * Successivamente, valida rigorosamente il puntatore tramite find_zone_by_ptr() e 
 * find_block_by_ptr() per prevenire attacchi o crash. Se possibile, riduce o 
 * espande il blocco sul posto; altrimenti, esegue un'allocazione ex-novo seguita da memcpy.
 * 
 * @param ptr Puntatore al blocco di memoria precedentemente allocato.
 * @param size Nuova dimensione richiesta dall'utente.
 * @return void* Puntatore alla memoria riallocata, o NULL in caso di fallimento.
 */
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