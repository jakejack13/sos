/**
 * Library of hash functions
 */

#ifndef _STDHASH_H_
#define _STDHASH_H_

#include "stdlib/stdtypes.h"

/** Returns the 32 bit FNV-1a hash of the first `n` bytes of `data` */
unsigned int fnv_1a(const void *data, size_t n);

#endif //_STDHASH_H_
