#include "../includes/malloc.h"
#include <stdlib.h>
#include <string.h>

int main(void) {
    char *c = malloc(45);

    if (c) {
        strcpy(c, "Hello 42 School - Allocator Memory Dump Test!");
        
        show_alloc_mem_hex();
        
        free(c);
    }
    
    return (0);
}