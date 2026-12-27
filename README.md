# malloc

Reimplementazione in C di `malloc`, `free` e `realloc` come libreria condivisa, costruita direttamente su `mmap` e `munmap`. Progetto della 42 Firenze.

## Come funziona

Le richieste sono divise in tre categorie. Per quelle piccole la memoria viene chiesta al kernel a zone, così molte allocazioni condividono una sola `mmap`.

| Categoria | Dimensione richiesta | Memoria |
| --- | --- | --- |
| TINY | fino a 128 byte | zona condivisa, almeno 100 blocchi |
| SMALL | da 129 a 512 byte | zona condivisa, almeno 100 blocchi |
| LARGE | oltre 512 byte | una `mmap` dedicata |

La dimensione di ogni zona è arrotondata alla pagina di sistema, letta con `sysconf(_SC_PAGESIZE)`.

```text
zona:    [ t_zone | blocco | blocco | blocco libero ............ ]
blocco:  [ size + flag | prev_size | dati utente ]
```

### Scelte principali

- **Flag dentro `size`:** i blocchi sono allineati a 16 byte, quindi i 4 bit più bassi della dimensione sono sempre zero. Tre di questi conservano lo stato (libero o occupato) e la categoria, senza campi aggiuntivi.
- **Puntatori nel payload:** in un blocco libero, i puntatori `next` e `back` della free list occupano lo spazio dei dati utente, tramite una `union`.
- **First-fit con split:** si usa il primo blocco libero abbastanza grande. Se avanza spazio, il resto diventa un nuovo blocco libero.
- **Coalescing:** `free` unisce il blocco con i vicini liberi. `prev_size` permette di raggiungere quello precedente in O(1).
- **`realloc` sul posto:** quando può, riduce il blocco o lo estende nel vicino libero, evitando copie e nuove `mmap`.
- **Memoria restituita al kernel:** quando una zona non ha più blocchi occupati, viene liberata con `munmap`.
- **Concorrenza:** un unico mutex globale, inizializzato staticamente, protegge lo stato dell'allocatore.

## Compilazione

Richiede Linux, `make` e un compilatore C.

```bash
make
```

Produce `libft_malloc_$HOSTTYPE.so` e il link simbolico `libft_malloc.so`.

Per usarla in un programma:

```bash
cc main.c -I includes -L. -lft_malloc -o programma
LD_LIBRARY_PATH=. ./programma
```

## Test

| Comando | Contenuto |
| --- | --- |
| `make t0` | casi di base |
| `make t1` | casi limite |
| `make t2` | stress |
| `make t3` | più thread |
| `make t4` | dump esadecimale |

## Debug

- `show_alloc_mem()` stampa le zone e i blocchi occupati.
- `show_free_mem()` stampa i blocchi liberi.
- `show_alloc_mem_hex()` stampa il contenuto della memoria in esadecimale.
- La variabile d'ambiente `MALLOC_DEBUG` attiva i log interni: `MALLOC_DEBUG=1 LD_LIBRARY_PATH=. ./programma`.

## Stato

`malloc`, `free` e `realloc` sono completi. `calloc` non è implementata.

## Struttura

```text
includes/   API pubblica e strutture interne
src/        malloc, free, realloc
src/core/   allocazione e liberazione per categoria
src/utils/  zone, blocchi e free list
src/debug/  funzioni di stampa
test/       programmi di test
```
