#include "../../includes/malloc_internal.h"
#include <errno.h>
#include <sys/mman.h>

void    return_memory_to_kernel(t_zone *assigned_zone){
    int status_returned = munmap(assigned_zone, assigned_zone->zone_size);
    if (status_returned == -1){
        perror("munmap");
        errno = EINVAL;
        DEBUG_LOG_STR("errore in munmap per zona=");
        DEBUG_LOG_HEX(assigned_zone);
    }
}
