#include "../../includes/malloc_internal.h"

/**
 * @brief Individua la zona di memoria (mmap) che contiene un puntatore specifico.
 * 
 * Essenziale per la sicurezza delle operazioni di free() e realloc(). Verifica 
 * rigorosamente che l'indirizzo rientri nei confini fisici di una delle zone 
 * attive, scansionando in ordine le liste LARGE, SMALL e TINY. Questo previene 
 * tentativi di liberare memoria non allocata dalla libreria (es. puntatori allo stack).
 * 
 * @param ptr Il puntatore (fornito dall'utente) da validare.
 * @return t_zone* Puntatore ai metadati della zona trovata, o NULL se il puntatore è invalido.
 */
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

/**
 * @brief Recupera la zona di appartenenza di un blocco noto calcolandone i limiti.
 * 
 * Poiché le chiamate a mmap non garantiscono che le nuove pagine vengano 
 * allocate in posizioni fisicamente contigue nello spazio degli indirizzi virtuali, 
 * non è possibile fare supposizioni lineari basate sui puntatori della lista. 
 * La funzione calcola i limiti effettivi (start/end) di ciascuna zona per verificare 
 * matematicamente l'inclusione del blocco.
 * 
 * @param head_zone Puntatore alla lista delle zone da scansionare.
 * @param block Puntatore all'header del blocco da cercare.
 * @return t_zone* Puntatore alla zona corrispondente, o NULL se non trovata.
 */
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

/**
 * @brief Rimuove una zona dalla sua lista collegata globale (Singly-Linked List).
 * 
 * Utilizzata durante la fase di smantellamento (munmap) quando una pagina 
 * TINY o SMALL si svuota completamente, oppure quando si libera un blocco LARGE.
 * Ripristina i puntatori dei nodi adiacenti per mantenere l'integrità della lista.
 * 
 * @param head_zone Indirizzo del puntatore alla testa della lista (es. &malloc_zones.tiny_zones).
 * @param zone_to_delete Puntatore alla zona da scollegare.
 */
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

/**
 * @brief Inserisce una nuova pagina di memoria in testa alla lista delle zone.
 * 
 * @param head_zone Indirizzo del puntatore alla testa della lista.
 * @param new_zone Puntatore ai metadati della nuova zona.
 */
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

/**
 * @brief Formatta i metadati di una nuova area di memoria appena mappata.
 * 
 * Registra le dimensioni totali (indispensabili per i calcoli di boundary checking) e 
 * la categoria di appartenenza (TINY, SMALL, LARGE), per poi agganciarla alla 
 * struttura dati globale dell'allocatore.
 * 
 * @param head_zone Lista a cui aggiungere la zona.
 * @param new_zone Puntatore all'inizio dell'area mappata.
 * @param area Identificatore della categoria.
 * @param zone_size Dimensione totale allocata dal kernel per questa pagina.
 */
void    initialize_zone(t_zone **head_zone, t_zone *new_zone, ZONE_AREA area, size_t zone_size){
    add_new_zone(head_zone, new_zone);
    new_zone->zone_area = area;
    new_zone->zone_size = zone_size;
}


ZONE_AREA  get_zone_from_size(size_t size){
    if (is_tiny_area(size)) return TINY;

    if (is_small_area(size)) return SMALL;

    return (LARGE);
}