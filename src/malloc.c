#include "../includes/malloc_internal.h"
#include "../includes/malloc.h"
#include <stdint.h>
#include <pthread.h>
#include <stdlib.h>
#include <stdio.h>
#include <sys/mman.h>
#include <stddef.h>
#include <unistd.h>

#ifdef DEBUG
/**
 * @brief Controlla i memory leak al termine del programma (solo in build DEBUG).
 * 
 * L'attributo __attribute__((destructor)) forza l'esecuzione di questa funzione 
 * alla chiusura del processo o allo scaricamento della libreria condivisa. 
 * Viene compilata solo se la macro DEBUG è definita, per evitare falsi positivi 
 * o interferenze quando la libreria è iniettata tramite LD_PRELOAD in 
 * applicazioni multithread di terze parti.
 */
__attribute__((destructor)) void check_leaks() {
    bool has_leaks = false;
    
    if (malloc_zones.tiny_zones != NULL || 
        malloc_zones.small_zones != NULL || 
        malloc_zones.large_zones != NULL) {
        has_leaks = true;
    }

    if (has_leaks) {
        print_str("⚠️ LEAK RILEVATI ⚠️\n");
        show_alloc_mem();
    } else {
        DEBUG_LOG_STR("✅ Nessun leak rilevato.\n");
    }
}
#endif

/**
 * @brief Istanza globale per la gestione dello stato dell'allocatore.
 * 
 * L'inizializzazione statica di PTHREAD_MUTEX_INITIALIZER garantisce che il 
 * lock sia pronto e valido ancor prima che qualsiasi thread possa invocare malloc().
 */
g_malloc_zones  malloc_zones = {
    .mutex = PTHREAD_MUTEX_INITIALIZER,
};

/**
 * @brief Inizializza i parametri di sistema (Lazy Initialization).
 * 
 * Invocata esclusivamente alla prima chiamata utile di malloc(). Configura il 
 * debug tramite variabili d'ambiente, ottiene la grandezza effettiva della 
 * pagina fisica del sistema ospite (tramite sysconf) e pre-calcola la 
 * dimensione totale da richiedere a mmap per le zone TINY e SMALL (100 blocchi).
 */
static inline void init_fundamental_stuffs(){

    const char    *result = getenv(MALLOC_ENV_VARIABLE);
    malloc_zones.debug_mode = result == NULL ? false : true;

    malloc_zones.tiny_zones = NULL;
    malloc_zones.small_zones = NULL;
    malloc_zones.large_zones = NULL;
    malloc_zones.first_tiny_block_free = NULL;
    malloc_zones.first_small_block_free = NULL;
    
    // Recupera dinamicamente la dimensione della pagina di sistema (solitamente 4096 byte)
    malloc_zones.system_pages_size = sysconf(_SC_PAGESIZE);

    // Calcola lo spazio necessario per ospitare 100 allocazioni massime più i relativi metadati
    size_t  RAW_TINY_SIZE = sizeof(t_zone) + (100 * (LIMIT_TINY_ZONE_AREA + sizeof(t_block)));
    size_t  RAW_SMALL_SIZE = sizeof(t_zone) + (100 * (LIMIT_SMALL_ZONE_AREA + sizeof(t_block)));

    // Arrotonda la grandezza delle zone al multiplo di pagina successivo per ottimizzare le mmap
    malloc_zones.tiny_mmap_pages_size = ALIGN_PAGES(RAW_TINY_SIZE, malloc_zones.system_pages_size);
    malloc_zones.small_mmap_pages_size = ALIGN_PAGES(RAW_SMALL_SIZE, malloc_zones.system_pages_size);
}

/**
 * @brief API standard per l'allocazione dinamica della memoria.
 * 
 * Gestisce l'intera procedura di allocazione in modo thread-safe. Allinea 
 * matematicamente le dimensioni richieste per ragioni di performance e architettura, 
 * per poi instradare la logica verso l'handler appropriato (TINY, SMALL o LARGE).
 * 
 * @param size Quantità di byte richiesti dall'utente.
 * @return void* Puntatore alla memoria allocata, o NULL in caso di fallimento o overflow.
 */
void    *malloc(size_t size){
    
    // Assicura l'accesso esclusivo alla memoria globale condivisa (Thread-Safety)
    pthread_mutex_lock(&malloc_zones.mutex);

    // Previene attacchi di Integer Overflow o richieste eccedenti i limiti hardware
    if (size >= __SIZE_MAX__ - sizeof(t_block) - sizeof(t_zone)){
        pthread_mutex_unlock(&malloc_zones.mutex);
        DEBUG_LOG_STR("Allocazione invalida rilevata\n");
        return (NULL);
    }

    // Lazy initialization: eseguita solo la prima volta
    if (malloc_zones.system_pages_size == 0){
        init_fundamental_stuffs();
    }

    void    *final_ptr = NULL;
    
    // Aggiunge la dimensione dei metadati e allinea l'intero blocco a 16 byte
    size_t  block_size = ALIGN_16(size + sizeof(t_block));

    // Instradamento (Routing) dell'allocazione in base alla dimensione
    if (is_large_area(size)){
        final_ptr = alloc_large_area(block_size);
    }
    else if (is_tiny_area(size)){
        final_ptr = request_generic_memory(&malloc_zones.tiny_zones,  
            &malloc_zones.first_tiny_block_free, block_size, TINY);
    }
    else if (is_small_area(size)){
        final_ptr = request_generic_memory( &malloc_zones.small_zones,
            &malloc_zones.first_small_block_free, block_size, SMALL);
    }

    pthread_mutex_unlock(&malloc_zones.mutex);
    
    return (final_ptr);
}