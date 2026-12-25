/** Implementation of a generic map */
#ifndef _MAP_H_
#define _MAP_H_

#include "stdlib/stdtypes.h"

/** Data structure for a generic map. Keys are compared by the bytes they point to.
 * The map stores the key and value pointers, so what they point to must outlive their entry */
struct map {
    /** The table of buckets, each of which is a chain of entries */
    struct entry **table;
    /** The number of entries in the map */
    size_t used;
    /** The number of buckets in the table */
    size_t size;
};

/** Initializes a new hashtable */
void map_init(struct map *m);

/** Frees the hashtable from memory */
void map_free(struct map *m);

/** Adds the key/value pair to the hashtable, replacing the value if the key is
 * already present. The key is size bytes long. Does nothing if out of memory */
void map_put(struct map *m, void *key, void *value, size_t size);

/** Gets the value associated with the specified key of size bytes, or NULL if there is none */
void *map_get(struct map *m, void *key, size_t size);

/** Returns true if the hashtable contains the key of size bytes, false otherwise */
bool map_contains(struct map *m, void *key, size_t size);

#endif //_MAP_H_
