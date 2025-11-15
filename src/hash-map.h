#ifndef ARRAY_LIST_H
#define ARRAY_LIST_H

#include <stdbool.h>
#include <stdio.h>

typedef struct HashMap_Bucket {
  size_t hash;
  void *value;
  struct HashMap_Bucket *next;
} HashMap_Bucket;

typedef struct {
  HashMap_Bucket *buckets;
  size_t capicity;
  size_t len;
  size_t value_size;
} HashMap;

HashMap HashMap_init(size_t);
bool HashMap_set(HashMap *, const char *, void *);
const void *HashMap_get(HashMap *, const char *);
bool HashMap_remove(HashMap *, const char *);
void HashMap_clear(HashMap *);
void HashMap_free(HashMap *);

#endif
