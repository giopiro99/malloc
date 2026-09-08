#include "../../includes/malloc_internal.h"
#include <unistd.h>

static inline void  print_hex_byte(unsigned char c){
    char    *base = "0123456789ABCDEF";

    write(STDOUT_FILENO, &base[c / 16], 1);

    write(STDOUT_FILENO, &base[c % 16], 1);
}

static inline void  print_hex_payload(t_block *current_block, size_t payload_size){
    unsigned char   *data = (unsigned char *)current_block->payload.data;
    size_t  print_limit = payload_size > 32 ? 32 : payload_size;
    
    for (size_t i = 0; i < print_limit; i += 16){
        print_str("      ");
        print_hex_address(&data[i]);
        print_str(": ");
        
        size_t chunk_end = (i + 16 < print_limit) ? (i + 16) : print_limit;
        
        for (size_t j = i; j < chunk_end; j++){
            print_hex_byte(data[j]);
            print_str(" ");
        }
        
        for (size_t j = chunk_end - i; j < 16; j++) {
            print_str("   ");
        }
        
        print_str(" |");
        
        for (size_t j = i; j < chunk_end; j++){
            if (data[j] >= 32 && data[j] <= 126)
                write(STDOUT_FILENO, &data[j], 1);
            else
                write(STDOUT_FILENO, ".", 1);
        }
        print_str("|\n");
    }

    if (payload_size > 32){
        print_str("      .....truncated\n");
    }
}

static inline size_t  print_generic_zones(t_zone *head_zone, char *label){
    size_t  total_allocated = 0;
    while (head_zone != NULL)
    {
        print_str(label);
        print_hex_address((void*)head_zone);
        print_str("\n");
        void    *end_zone = (void *)((char *)head_zone + head_zone->zone_size);
        t_block *current_block = (t_block *)((char *)head_zone + sizeof(t_zone));
        while ((void *)current_block > (void *)head_zone && (void *)current_block < end_zone){
            size_t current_block_size = get_size(current_block->size);
            if (!(is_free(current_block->size))){
                size_t  payload_size = current_block_size - sizeof(t_block);
                void    *end_block = ((char *)current_block + payload_size);
                print_hex_address((void *)current_block);
                print_str(" - ");
                print_hex_address((void *)end_block);
                print_str(" : ");
                print_nbr(payload_size);
                print_str("\n");

                print_hex_payload(current_block, payload_size);

                total_allocated += payload_size;
            }

            current_block = (t_block *)((char *)current_block + current_block_size);
        }
        head_zone = head_zone->next_zone;
    }

    return (total_allocated);
}

static inline size_t  print_large_zones(){
    size_t  total_allocated = 0;
    t_zone  *large_zone = malloc_zones.large_zones;
    while (large_zone != NULL){
        print_str("LARGE :  ");
        print_hex_address((void *)large_zone);
        print_str("\n");
        t_block *current_block = (t_block *)((char *)large_zone + sizeof(t_zone));
        if (!is_free(current_block->size)){
            size_t  payload_size = get_size(current_block->size);
            void    *end_block = ((char *)current_block + payload_size);
            print_hex_address((void *)current_block);
            print_str(" - ");
            print_hex_address((void *)end_block);
            print_str(" : ");
            print_nbr(payload_size);
            print_str("\n");
            
            print_hex_payload(current_block, payload_size);

            total_allocated += payload_size;
        }
        large_zone = large_zone->next_zone;
    }
    return (total_allocated);
}

void    show_alloc_mem_hex(){
    pthread_mutex_lock(&malloc_zones.mutex);

    size_t  total_allocated = 0;
    if (malloc_zones.tiny_zones == NULL && malloc_zones.small_zones == NULL && malloc_zones.large_zones == NULL){
        pthread_mutex_unlock(&malloc_zones.mutex);
        return ;
    }
    total_allocated += print_generic_zones(malloc_zones.tiny_zones, "TINY : ");
    total_allocated += print_generic_zones(malloc_zones.small_zones, "SMALL : ");
    total_allocated += print_large_zones();
    print_str("Total : ");
    print_nbr(total_allocated);
    print_str(" bytes\n\n");
    pthread_mutex_unlock(&malloc_zones.mutex);
}