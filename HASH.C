/* Hash tables.
   Copyright (C) Free Software Foundation, Inc.

This file is part of GNU Wget.

GNU Wget is free software; you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation; either version 3 of the License, or
(at your option) any later version.

GNU Wget is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with Wget.  If not, see <http://www.gnu.org/licenses/>.  */

#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <string.h>
#include <limits.h>
#include "wget.h"
#include "utils.h"
#include "hash.h"

#define HASH_MAX_FULLNESS 0.75
#define HASH_RESIZE_FACTOR 2

struct cell {
  void *key;
  void *value;
};

typedef unsigned long (*hashfun_t) (const void *);
typedef int (*testfun_t) (const void *, const void *);

struct hash_table {
  hashfun_t hash_function;
  testfun_t test_function;

  struct cell *cells;
  int size;

  int count;
  int resize_threshold;
  int prime_offset;
};

#define INVALID_PTR ((void *) ~(uintptr_t) 0)
#ifndef UCHAR_MAX
# define UCHAR_MAX 0xff
#endif
#define INVALID_PTR_CHAR UCHAR_MAX

#define CELL_OCCUPIED(c) ((c)->key != INVALID_PTR)
#define CLEAR_CELL(c) ((c)->key = INVALID_PTR)
#define NEXT_CELL(c, cells, size) (c != cells + (size - 1) ? c + 1 : cells)
#define FOREACH_OCCUPIED_ADJACENT(c, cells, size)  \
  for (; CELL_OCCUPIED (c); c = NEXT_CELL (c, cells, size))

#define HASH_POSITION(key, hashfun, size) ((hashfun) (key) % size)

static int
prime_size (int size, int *prime_offset)
{
  static const int primes[] = {
    13, 19, 29, 41, 59, 79, 107, 149, 197, 263, 347, 457, 599, 787, 1031,
    1361, 1777, 2333, 3037, 3967, 5167, 6719, 8737, 11369, 14783,
    19219, 24989, 32491, 42257, 54941, 71429, 92861, 120721, 156941,
    204047, 265271, 344857, 448321, 582821, 757693, 985003, 1280519,
    1664681, 2164111, 2813353, 3657361, 4754591, 6180989, 8035301,
    10445899, 13579681, 17653589, 22949669, 29834603, 38784989,
    50420551, 65546729, 85210757, 110774011, 144006217, 187208107,
    243370577, 316381771, 411296309, 534685237, 695090819, 903618083,
    1174703521, 1527114613, 1837299131, 2147483647
  };
  int i;

  for (i = *prime_offset; i < countof (primes); i++)
    if (primes[i] >= size)
      {
        *prime_offset = i + 1;
        return primes[i];
      }

  abort ();
}

static int cmp_pointer (const void *, const void *);

struct hash_table *
hash_table_new (int items,
                unsigned long (*hash_function) (const void *),
                int (*test_function) (const void *, const void *))
{
  int size;
  struct hash_table *ht = xnew (struct hash_table);

  ht->hash_function = hash_function ? hash_function : hash_pointer;
  ht->test_function = test_function ? test_function : cmp_pointer;

  ht->prime_offset = 0;

  size = (int)(1 + items / HASH_MAX_FULLNESS);
  size = prime_size (size, &ht->prime_offset);
  ht->size = size;
  ht->resize_threshold = (int)(size * HASH_MAX_FULLNESS);

  ht->cells = xnew_array (struct cell, ht->size);

  memset (ht->cells, INVALID_PTR_CHAR, size * sizeof (struct cell));

  ht->count = 0;

  return ht;
}

void
hash_table_destroy (struct hash_table *ht)
{
  xfree (ht->cells);
  xfree (ht);
}

static __inline struct cell *
find_cell (const struct hash_table *ht, const void *key)
{
  struct cell *cells = ht->cells;
  int size = ht->size;
  struct cell *c = cells + HASH_POSITION (key, ht->hash_function, size);
  testfun_t equals = ht->test_function;

  FOREACH_OCCUPIED_ADJACENT (c, cells, size)
    if (equals (key, c->key))
      break;
  return c;
}

void *
hash_table_get (const struct hash_table *ht, const void *key)
{
  struct cell *c = find_cell (ht, key);
  if (CELL_OCCUPIED (c))
    return c->value;
  else
    return NULL;
}

int
hash_table_get_pair (const struct hash_table *ht, const void *lookup_key,
                     void *orig_key, void *value)
{
  struct cell *c = find_cell (ht, lookup_key);
  if (CELL_OCCUPIED (c))
    {
      if (orig_key)
        *(void **)orig_key = c->key;
      if (value)
        *(void **)value = c->value;
      return 1;
    }
  else
    return 0;
}

int
hash_table_contains (const struct hash_table *ht, const void *key)
{
  struct cell *c = find_cell (ht, key);
  return CELL_OCCUPIED (c);
}

static void
grow_hash_table (struct hash_table *ht)
{
  hashfun_t hasher = ht->hash_function;
  struct cell *old_cells = ht->cells;
  struct cell *old_end   = ht->cells + ht->size;
  struct cell *c, *cells;
  int newsize;

  newsize = prime_size (ht->size * HASH_RESIZE_FACTOR, &ht->prime_offset);

  ht->size = newsize;
  ht->resize_threshold = (int)(newsize * HASH_MAX_FULLNESS);

  cells = xnew_array (struct cell, newsize);
  memset (cells, INVALID_PTR_CHAR, newsize * sizeof (struct cell));
  ht->cells = cells;

  for (c = old_cells; c < old_end; c++)
    if (CELL_OCCUPIED (c))
      {
        struct cell *new_c;
        new_c = cells + HASH_POSITION (c->key, hasher, newsize);
        FOREACH_OCCUPIED_ADJACENT (new_c, cells, newsize)
          ;
        *new_c = *c;
      }

  xfree (old_cells);
}

void
hash_table_put (struct hash_table *ht, const void *key, void *value)
{
  struct cell *c = find_cell (ht, key);
  if (CELL_OCCUPIED (c))
    {
      c->key   = (void *)key;
      c->value = value;
      return;
    }

  if (ht->count >= ht->resize_threshold)
    {
      grow_hash_table (ht);
      c = find_cell (ht, key);
    }

  ++ht->count;
  c->key   = (void *)key;
  c->value = value;
}

int
hash_table_remove (struct hash_table *ht, const void *key)
{
  struct cell *c = find_cell (ht, key);
  if (!CELL_OCCUPIED (c))
    return 0;
  else
    {
      int size = ht->size;
      struct cell *cells = ht->cells;
      hashfun_t hasher = ht->hash_function;

      CLEAR_CELL (c);
      --ht->count;

      c = NEXT_CELL (c, cells, size);
      FOREACH_OCCUPIED_ADJACENT (c, cells, size)
        {
          const void *key2 = c->key;
          struct cell *c_new;

          c_new = cells + HASH_POSITION (key2, hasher, size);
          FOREACH_OCCUPIED_ADJACENT (c_new, cells, size)
            if (key2 == c_new->key)
              goto next_rehash;

          *c_new = *c;
          CLEAR_CELL (c);

        next_rehash:
          ;
        }
      return 1;
    }
}

void
hash_table_clear (struct hash_table *ht)
{
  memset (ht->cells, INVALID_PTR_CHAR, ht->size * sizeof (struct cell));
  ht->count = 0;
}

void
hash_table_for_each (struct hash_table *ht,
                     int (*fn) (void *, void *, void *), void *arg)
{
  struct cell *c = ht->cells;
  struct cell *end = ht->cells + ht->size;

  for (; c < end; c++)
    if (CELL_OCCUPIED (c))
      {
        void *key;
      repeat:
        key = c->key;
        if (fn (key, c->value, arg))
          return;
        if (c->key != key && CELL_OCCUPIED (c))
          goto repeat;
      }
}

void
hash_table_iterate (struct hash_table *ht, hash_table_iterator *iter)
{
  iter->pos = ht->cells;
  iter->end = ht->cells + ht->size;
}

int
hash_table_iter_next (hash_table_iterator *iter)
{
  struct cell *c = iter->pos;
  struct cell *end = iter->end;
  for (; c < end; c++)
    if (CELL_OCCUPIED (c))
      {
        iter->key = c->key;
        iter->value = c->value;
        iter->pos = c + 1;
        return 1;
      }
  return 0;
}

int
hash_table_count (const struct hash_table *ht)
{
  return ht->count;
}

static unsigned long
hash_string (const void *key)
{
  const char *p = key;
  unsigned int h = *p;
  
  if (h)
    for (p += 1; *p != '\0'; p++)
      h = (h << 5) - h + *p;
  
  return h;
}

static int
cmp_string (const void *s1, const void *s2)
{
  return !strcmp ((const char *)s1, (const char *)s2);
}

struct hash_table *
make_string_hash_table (int items)
{
  return hash_table_new (items, hash_string, cmp_string);
}

static unsigned long
hash_string_nocase (const void *key)
{
  const char *p = key;
  unsigned int h = TOLOWER (*p);
  
  if (h)
    for (p += 1; *p != '\0'; p++)
      h = (h << 5) - h + TOLOWER (*p);
  
  return h;
}

static int
string_cmp_nocase (const void *s1, const void *s2)
{
  return !strcasecmp ((const char *)s1, (const char *)s2);
}

struct hash_table *
make_nocase_string_hash_table (int items)
{
  return hash_table_new (items, hash_string_nocase, string_cmp_nocase);
}

unsigned long
hash_pointer (const void *ptr)
{
  uintptr_t key = (uintptr_t) ptr;
  key += (key << 12);
  key ^= (key >> 22);
  key += (key << 4);
  key ^= (key >> 9);
  key += (key << 10);
  key ^= (key >> 2);
  key += (key << 7);
  key ^= (key >> 12);
#if SIZEOF_VOID_P > 4
  key += (key << 44);
  key ^= (key >> 54);
  key += (key << 36);
  key ^= (key >> 41);
  key += (key << 42);
  key ^= (key >> 34);
  key += (key << 39);
  key ^= (key >> 44);
#endif
  return (unsigned long) key;
}

static int
cmp_pointer (const void *ptr1, const void *ptr2)
{
  return ptr1 == ptr2;
}
