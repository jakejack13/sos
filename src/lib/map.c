#include "lib/map.h"

#include "stdlib/stdalloc.h"
#include "stdlib/stdhash.h"
#include "stdlib/stdstr.h"

/** The number of buckets in a new map */
#define DEFAULT_SIZE 16

/** Structure of an entry in the map */
struct entry {
    /** The key associated with the entry */
    void *key;
    /** The value associated with the entry */
    void *value;
    /** The size of the key in bytes */
    size_t key_size;
    /** The hash of the key */
    unsigned int hash;
    /** The next entry in the same bucket */
    struct entry *next;
};

/** Finds the entry with the given key. Returns NULL if there is none */
static struct entry *find_entry(struct map *m, void *key, size_t size, unsigned int hash) {
    if (m->size == 0) return NULL;
    for (struct entry *e = m->table[hash % m->size]; e != NULL; e = e->next) {
        if (e->hash == hash && e->key_size == size && memcmp(e->key, key, size) == 0) return e;
    }
    return NULL;
}

/** Moves all entries to a table with the given number of buckets. If there is no
 * memory for one, the map keeps its table and its chains get longer instead */
static void map_resize(struct map *m, size_t size) {
    struct entry **table = calloc(size, sizeof(struct entry *));
    if (table == NULL) return;

    for (size_t i = 0; i < m->size; i++) {
        struct entry *e = m->table[i];
        while (e != NULL) {
            struct entry *next = e->next;
            e->next = table[e->hash % size];
            table[e->hash % size] = e;
            e = next;
        }
    }
    free(m->table);
    m->table = table;
    m->size = size;
}

void map_init(struct map *m) {
    m->table = NULL;
    m->used = 0;
    m->size = 0;
    map_resize(m, DEFAULT_SIZE);
}

void map_free(struct map *m) {
    for (size_t i = 0; i < m->size; i++) {
        struct entry *e = m->table[i];
        while (e != NULL) {
            struct entry *next = e->next;
            free(e);
            e = next;
        }
    }
    free(m->table);
    m->table = NULL;
    m->used = 0;
    m->size = 0;
}

void map_put(struct map *m, void *key, void *value, size_t size) {
    unsigned int hash = fnv_1a(key, size);
    struct entry *e = find_entry(m, key, size, hash);
    if (e != NULL) {
        e->value = value;
        return;
    }

    if (m->used * 2 >= m->size) map_resize(m, m->size == 0 ? DEFAULT_SIZE : m->size * 2);
    if (m->size == 0) return;
    e = malloc(sizeof(struct entry));
    if (e == NULL) return;

    e->key = key;
    e->value = value;
    e->key_size = size;
    e->hash = hash;
    e->next = m->table[hash % m->size];
    m->table[hash % m->size] = e;
    m->used++;
}

void *map_get(struct map *m, void *key, size_t size) {
    struct entry *e = find_entry(m, key, size, fnv_1a(key, size));
    return e != NULL ? e->value : NULL;
}

bool map_contains(struct map *m, void *key, size_t size) {
    return find_entry(m, key, size, fnv_1a(key, size)) != NULL;
}
