#ifndef MALLOC_INTERNAL_H
# define MALLOC_INTERNAL_H

#include <stddef.h>
#include <stdbool.h>
#include <stdio.h>
#include <pthread.h>

/**
 * @def is_free(size)
 * @brief Verifica se il blocco di memoria è libero leggendo il flag di stato.
 *
 * @note Meccanismo bitwise: Applica l'operatore AND logico (&) con 1 per isolare 
 * il bit meno significativo. Se il bit è 1, il blocco è occupato (restituisce false). 
 * Se il bit è 0, il blocco è libero (restituisce true).
 */
#define is_free(size) ((((size) & 1)) ? false : true)

/**
 * @def set_free(size)
 * @brief Imposta lo stato del blocco come "libero".
 *
 * @note Meccanismo bitwise: Inverte 1 (00000001) in ~1 (11111110) e applica 
 * l'operatore AND (&) alla size. Questo forza il bit meno significativo a 0 
 * per marcare il blocco come libero, lasciando intatti tutti gli altri bit.
 */
#define set_free(size) ((size) &= ~1)

/**
 * @def set_allocated(size)
 * @brief Imposta lo stato del blocco come "occupato".
 *
 * @note Meccanismo bitwise: Applica l'operatore OR logico (|) con 1 (00000001). 
 * Questo forza esclusivamente il bit meno significativo a 1 (flag di allocazione), 
 * senza alterare la grandezza reale del blocco o gli altri flag.
 */
#define set_allocated(size) ((size) |= 1)

/**
 * @def set_zone(size, zone)
 * @brief Memorizza il tipo di zona (TINY, SMALL, LARGE) nei metadati del blocco.
 *
 * Sfrutta i bit in posizione 1 e 2 (partendo dal bit 0) per immagazzinare 
 * il valore dell'enum ZONE_AREA: 00 per TINY, 01 per SMALL, 10 per LARGE.
 *
 * @note Meccanismo bitwise: 6 in binario è 0110. L'operazione `& ~6` azzera 
 * i bit in posizione 1 e 2 per "pulire" lo spazio. Poi si esegue uno shift a 
 * sinistra della variabile `zone` (`zone << 1`) per allinearla a quei due bit 
 * e la si sovrascrive con l'operatore OR (|).
 */
#define set_zone(size, zone) ((size) = ((size) & ~6) | ((zone) << 1))

/**
 * @def get_zone(size)
 * @brief Estrae il tipo di zona del blocco leggendo i flag nei metadati.
 *
 * @note Meccanismo bitwise: Applica una maschera AND con 6 (0110 in binario) 
 * per isolare i bit in posizione 1 e 2. Lo shift a destra di 1 (`>> 1`) 
 * riporta il numero estratto alla sua forma originale (0, 1 o 2), facendolo 
 * coincidere perfettamente con i valori dell'enum ZONE_AREA.
 */
#define get_zone(size) (((size) & 6) >> 1)

/**
 * @def get_size(size)
 * @brief Estrae la dimensione reale del blocco isolandola dai bit di flag.
 * 
 * Poiché le allocazioni sono allineate a 16 byte, i 4 bit meno significativi 
 * della dimensione reale sono sempre zero. L'allocatore sfrutta questo spazio 
 * per immagazzinare metadati (es. stato di allocazione e tipo di zona). 
 * Questa macro rimuove i flag temporanei per restituire la grandezza effettiva.
 *
 * @note Meccanismo bitwise: 15 in binario è 00001111. Invertendolo con ~ 
 * si ottiene 11110000. L'operazione AND logica (&) azzera forzatamente i 4 bit 
 * meno significativi (i flag) mantenendo intatta la size originale.
 */
#define get_size(size) ((size) & ~15)

/**
 * @def ALIGN_16(size)
 * @brief Arrotonda la dimensione richiesta al multiplo di 16 byte successivo.
 * 
 * L'allineamento della memoria a 16 byte è uno standard fondamentale (specialmente su 
 * architetture a 64 bit) per garantire che qualsiasi tipo di dato inserito dall'utente 
 * possa essere letto e scritto dalla CPU senza penalità di performance.
 * 
 * @note Meccanismo bitwise: aggiunge 15 (0xF) per spingere il valore oltre la soglia 
 * del multiplo successivo, quindi applica una maschera AND con ~15 (che azzera i 4 bit 
 * meno significativi) per far scattare l'indirizzo all'esatto multiplo di 16.
 */
#define ALIGN_16(size) (((size) + 15) & ~15)

/**
 * @def ALIGN_PAGES(size, alignment)
 * @brief Arrotonda la memoria richiesta a un multiplo della dimensione della pagina del sistema.
 * 
 * Previene sprechi di memoria quando mmap richiede spazio. Ad esempio, se 
 * sysconf(_SC_PAGESIZE) restituisce 4096 byte e vengono richiesti 13000 byte, 
 * la macro arrotonderà l'allocazione a 16384 byte (4 pagine intere).
 */
#define ALIGN_PAGES(size, alignment) (((size) + (alignment - 1)) & ~(alignment - 1))

/**
 * @def LIMIT_TINY_ZONE_AREA
 * @brief Limite massimo in byte per le allocazioni di tipo TINY.
 * 
 * Secondo le specifiche del progetto, una zona deve poter contenere almeno 100 
 * allocazioni della sua dimensione massima. Lo spazio mappato per l'intera zona 
 * sarà quindi calcolato a runtime in base a questa costante.
 */
# define LIMIT_TINY_ZONE_AREA 128

/**
 * @def LIMIT_SMALL_ZONE_AREA
 * @brief Limite massimo in byte per le allocazioni di tipo SMALL.
 */
# define LIMIT_SMALL_ZONE_AREA 512


/**
 * @def MALLOC_ENV_VARIABLE
 * @brief Variabile d'ambiente utilizzata per attivare l'output di debug.
 */
# define MALLOC_ENV_VARIABLE "MALLOC_DEBUG"

/**
 * @def DEBUG_LOG_STR(msg)
 * @brief Stampa una stringa di debug solo se la modalità di debug è attiva.
 * 
 * @note Utilizza il costrutto `do { ... } while(0)` per garantire che la macro 
 * venga espansa in modo sicuro e compatto, specialmente quando inserita in 
 * istruzioni condizionali (if/else) senza parentesi graffe.
 */
# define DEBUG_LOG_STR(msg) \
    do{ \
        if (malloc_zones.debug_mode){ \
            print_str(msg); \
        } \
    } while(0)

/**
 * @def DEBUG_LOG_HEX(hex)
 * @brief Stampa un indirizzo in formato esadecimale (se il debug è attivo).
 */
# define DEBUG_LOG_HEX(hex) \
    do{ \
        if (malloc_zones.debug_mode){ \
            print_hex_address(hex); \
        } \
    } while(0)

/**
 * @def DEBUG_LOG_NBR(nbr)
 * @brief Stampa un numero intero (se il debug è attivo).
 */
# define DEBUG_LOG_NBR(nbr) \
    do{ \
        if (malloc_zones.debug_mode){ \
            print_nbr(nbr); \
        } \
    } while(0)


/**
 * @enum ZONE_AREA
 * @brief Classificazione delle zone di memoria allocate.
 * 
 * I valori sono mappati per combaciare perfettamente con la logica bitwise: 
 * 00 (TINY), 01 (SMALL) e 10 (LARGE). Questo permette di incorporare l'informazione 
 * della zona direttamente nei bit meno significativi della grandezza del blocco.
 */
typedef enum{
    TINY,  // 00
    SMALL, // 01
    LARGE  // 10
} ZONE_AREA;

/**
 * @struct s_block
 * @brief Intestazione (metadata) di 32 byte che precede ogni blocco in memoria.
 * 
 * L'utilizzo della `union` è una tecnica di ottimizzazione architetturale (Memory Overlap):
 * - Quando il blocco è **LIBERO**, lo spazio del payload viene sfruttato per immagazzinare 
 *   i puntatori `next` e `back` della doubly-linked list (16 byte totali su 64-bit).
 * - Quando il blocco è **OCCUPATO**, lo stesso spazio contiene esclusivamente i `data` dell'utente.
 * 
 * @note A causa dello spazio occupato dai puntatori, il payload minimo allocabile 
 * sarà sempre implicitamente arrotondato ad almeno 16 byte. Questo previene la 
 * sovrascrittura accidentale di blocchi adiacenti (e i conseguenti segfault) al 
 * momento della deallocazione.
 */
typedef struct s_block{
    size_t  size;
    size_t  prev_size;
    union {
        struct {
            struct s_block *next;
            struct s_block *back;
        } free_pointers;
        char data[0];
    } payload;
}   t_block;

/**
 * @struct s_zone
 * @brief Intestazione posta all'inizio di ogni singola pagina mappata tramite mmap.
 * 
 * @note La grandezza dei campi interni ammonta a 28 byte (8+8+8+4). Il compilatore 
 * inserisce automaticamente 4 byte di "padding" per portare la struttura a 32 byte. 
 * Questo comportamento garantisce che le letture del kernel siano ottimizzate e che 
 * il primo `s_block` situato subito dopo questa intestazione risulti perfettamente allineato.
 */
typedef struct s_zone{
    size_t                  zone_size;        // Grandezza totale dell'area allocata da mmap
    size_t                  allocated_blocks; // Contatore dei blocchi attivi per capire quando un-mappare
    struct s_zone*          next_zone;        // Puntatore alla successiva pagina della stessa categoria
    ZONE_AREA               zone_area;        // Identificatore della zona
}   t_zone;

/**
 * @struct s_malloc_zones
 * @brief Gestore dello stato globale dell'allocatore di memoria.
 * 
 * Struttura centralizzata che contiene tutti i riferimenti essenziali per il 
 * funzionamento della libreria: le liste delle pagine fisiche mappate, i puntatori 
 * in cima alle liste di blocchi liberi (per la ricerca veloce in O(N)) e le dimensioni 
 * delle pagine fisiche calcolate a runtime dal sistema.
 * 
 * @note Il `mutex` garantisce la thread-safety della libreria (es. in programmi 
 * concorrenti complessi gestiti tramite LD_PRELOAD) prevenendo race condition su 
 * letture e scritture dell'heap globale.
 */
typedef struct s_malloc_zones{
    t_zone          *tiny_zones;
    t_zone          *small_zones;
    t_zone          *large_zones;

    t_block         *first_tiny_block_free;
    t_block         *first_small_block_free;

    size_t          system_pages_size;
    size_t          tiny_mmap_pages_size;
    size_t          small_mmap_pages_size;

    bool            debug_mode;
    pthread_mutex_t mutex;
}   g_malloc_zones;

extern g_malloc_zones  malloc_zones;

//boolean_utils.c
bool    is_tiny_area(size_t size);
bool    is_small_area(size_t size);
bool    is_large_area(size_t size);

//free functions
void    try_free_large_ptr(t_zone *assigned_zone, void* ptr);
void    try_free_generic_memory(t_zone *assigned_area, void *ptr);

//block_utils.c
void    *handle_perfect_fit(t_block **first_free_block, t_block *block);
void    split_block(t_block **first_free_block, t_block *free_block, t_zone *assigned_zone, size_t block_size);
void    initialize_block(t_block *new_block, size_t prev_size, size_t block_size, ZONE_AREA area);
t_block *find_block_by_ptr(t_zone *assigned_zone, void *ptr);
void    try_to_update_prev_size(t_block *block, t_zone *assigned_zone);

//free_list.c
void    remove_block_from_free_list(t_block **first_free_block, t_block *block);
void    add_new_free_block(t_block **first_free_block, t_block *new_free_block);
void    initialize_free_block(t_block *new_free_block, size_t prev_size, size_t free_block_size, ZONE_AREA area);

//return_memory.c
void    return_memory_to_kernel(t_zone *assigned_zone);

//zone_utils.c
t_zone      *find_zone_by_ptr(void *ptr);
t_zone      *get_zone_from_block(t_zone **head_zone, t_block *block);
void        delete_zone_from_list(t_zone **head_zone, t_zone *zone_to_delete);
void        initialize_zone(t_zone **head_zone, t_zone *new_zone, ZONE_AREA area, size_t zone_size);
ZONE_AREA   get_zone_from_size(size_t size);

//core
void    *alloc_large_area(size_t block_size);
void    *request_generic_memory(t_zone **head_zone, t_block **first_free_block, size_t block_size,  ZONE_AREA area);

//debug
void    print_str(char *str);
void    print_nbr(size_t n);
void    print_hex_address(void *ptr);

#endif