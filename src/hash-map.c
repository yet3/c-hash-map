#include "hash-map.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define PTR_SIZE sizeof(void *)
#define INIT_CAPICITY 16

void print_bucket(HashMap_Bucket *bucket) {
  const HashMap_Bucket *linked_bucket = bucket;
  while (linked_bucket != NULL) {
    printf("%zu (%d)", linked_bucket->hash, *(int *)linked_bucket->value);

    linked_bucket = linked_bucket->next;
    if (linked_bucket != NULL) {
      printf(" -> ");
    }
  }
}

void print_buckets(HashMap_Bucket *buckets, const size_t *amt) {
  printf("\n");
  for (size_t i = 0; i < *amt; i++) {
    const HashMap_Bucket *bucket = &buckets[i];

    printf("[%zu]: ", i);
    if (bucket->hash != 0) {
      printf("%zu (%d)", bucket->hash, *(int *)bucket->value);

      if (bucket->next != NULL) {
        printf(" -> ");
        print_bucket(bucket->next);
      }

    } else {
      printf("Empty");
    }
    printf("\n");
  }
}

size_t hash_key(const char *key) {
  size_t result = 5381;
  int c;
  while ((c = *key++)) {
    result = ((result << 5) + result) + c;
  }
  return result;
}

//

HashMap HashMap_init(size_t value_size) {
  size_t cap = INIT_CAPICITY;
  return (HashMap){
      .buckets = calloc(cap, sizeof(HashMap_Bucket)),
      .capicity = cap,
      .len = 0,
      .value_size = value_size,
  };
}

bool HashMap_rehash_linked_buckets(HashMap_Bucket *buckets,
                                   HashMap_Bucket *bucket,
                                   size_t new_capicity) {
  HashMap_Bucket *linked_bucket = bucket;
  while (linked_bucket != NULL) {
    size_t new_idx = linked_bucket->hash % new_capicity;

    HashMap_Bucket *next_linked = linked_bucket->next;
    HashMap_Bucket *bucekt_in_arr = &buckets[new_idx];
    if (bucekt_in_arr->value == NULL) {
      linked_bucket->next = NULL;
      buckets[new_idx] = *linked_bucket;
      free(linked_bucket);
    } else {
      HashMap_Bucket *new_node = bucekt_in_arr;
      while (new_node != NULL && new_node->next != NULL) {
        new_node = new_node->next;
      }
      linked_bucket->next = NULL;
      new_node->next = linked_bucket;
    }
    linked_bucket = next_linked;
  }

  return false;
}

bool HashMap_rehash_buckets(HashMap *map, size_t new_capicity) {
  HashMap_Bucket *old_buckets = map->buckets;
  size_t old_capicity = map->capicity;

  HashMap_Bucket *new_buckets = calloc(new_capicity, sizeof(HashMap_Bucket));

  if (new_buckets == NULL) {
    fprintf(stderr, "Error re-allocating map's buckets\n");
    return false;
  }

  for (size_t i = 0; i < old_capicity; i++) {
    HashMap_Bucket *old_bucket = &old_buckets[i];
    if (old_bucket->value != NULL) {
      size_t new_idx = old_bucket->hash % new_capicity;

      HashMap_Bucket *new_bucket = &new_buckets[new_idx];
      if (new_bucket->value == NULL) {
        *new_bucket = *old_bucket;

        if (new_bucket->next != NULL) {
          HashMap_rehash_linked_buckets(new_buckets, new_bucket->next,
                                        new_capicity);
          new_bucket->next = NULL;
        }
      } else {
        HashMap_Bucket *linked_bucket = new_bucket->next;
        while (linked_bucket != NULL && linked_bucket->next != NULL) {
          linked_bucket = linked_bucket->next;
        }

        linked_bucket->next = malloc(sizeof(HashMap_Bucket));
        if (linked_bucket->next == NULL) {
          fprintf(stderr, "Error allocating memory for the bucket\n");
          return false;
        }
        linked_bucket->next = old_bucket;

        if (linked_bucket->next != NULL) {
          HashMap_rehash_linked_buckets(new_buckets, linked_bucket->next,
                                        new_capicity);
        }
      }
    }
  }

  map->buckets = new_buckets;
  free(old_buckets);
  map->capicity = new_capicity;

  return false;
}

bool HashMap_set(HashMap *map, const char *key, void *value) {
  if (map->len / (float)map->capicity >= 0.75) {
    HashMap_rehash_buckets(map, map->capicity * 2);
  }

  size_t hash = hash_key(key);
  size_t idx = hash % map->capicity;

  HashMap_Bucket *p_bucket = &map->buckets[idx];

  while (p_bucket->value != NULL) {
    HashMap_Bucket *node = p_bucket;
    while (node != NULL) {
      if (node->hash == hash) {
        memcpy(p_bucket->value, value, map->value_size);
        return true;
      }

      if (node->next == NULL) {
        break;
      }
      node = node->next;
    }

    node->next = malloc(sizeof(HashMap_Bucket));
    if (node->next == NULL) {
      fprintf(stderr, "Error allocating memory for the next bucket\n");
      return NULL;
    }
    p_bucket = node->next;
  }

  *p_bucket = (HashMap_Bucket){
      .value = malloc(map->value_size),
      .hash = hash,
      .next = NULL,
  };

  if (p_bucket->value == NULL) {
    fprintf(stderr,
            "Error allocating memory for the value in bucket with key: %s\n",
            key);
    return false;
  }

  memcpy(p_bucket->value, value, map->value_size);
  map->len++;

  return true;
}

const void *HashMap_get(HashMap *map, const char *key) {
  size_t hash = hash_key(key);
  size_t idx = hash % map->capicity;

  HashMap_Bucket *p_bucket = &map->buckets[idx];

  HashMap_Bucket *node = p_bucket;
  while (node != NULL) {
    if (node->hash == hash) {
      return node->value;
    }

    node = node->next;
  }

  return NULL;
}

bool HashMap_remove(HashMap *map, const char *key) {
  if (map->capicity > INIT_CAPICITY &&
      (float)map->len <= (float)map->capicity / 2 * 0.75) {
    HashMap_rehash_buckets(map, map->capicity / 2);
  }

  size_t hash = hash_key(key);
  size_t idx = hash % map->capicity;

  HashMap_Bucket *p_bucket = &map->buckets[idx];

  if (p_bucket->value == NULL) {
    return false;
  }

  if (p_bucket->hash == hash) {
    HashMap_Bucket *next_bucket = p_bucket->next;
    free(p_bucket->value);
    if (next_bucket != NULL) {
      *p_bucket = *next_bucket;
      free(next_bucket);
    } else {
      memset(p_bucket, 0, sizeof(HashMap_Bucket));
    }

    map->len--;
    return true;
  }

  HashMap_Bucket *prev_node = p_bucket;
  HashMap_Bucket *node = p_bucket->next;
  while (node != NULL) {
    if (node->hash == hash) {
      prev_node->next = node->next;
      free(node->value);
      free(node);
      map->len--;
      return true;
    }
  }

  return false;
}

void HashMap_clear(HashMap *map) {
  for (size_t i = 0; i < map->capicity; i++) {
    HashMap_Bucket *node = map->buckets[i].next;
    while (node != NULL) {
      HashMap_Bucket *next = node->next;
      free(node->value);
      free(node);
      node = next;
    }

    free(map->buckets[i].value);
  }
  if (map->capicity > INIT_CAPICITY) {
    map->buckets =
        realloc(map->buckets, sizeof(HashMap_Bucket) * INIT_CAPICITY);
  }

  map->capicity = INIT_CAPICITY;
  memset(map->buckets, 0, sizeof(HashMap_Bucket) * map->capicity);
  map->len = 0;
}

void HashMap_free(HashMap *map) {
  for (size_t i = 0; i < map->capicity; i++) {
    HashMap_Bucket *node = map->buckets[i].next;
    while (node != NULL) {
      HashMap_Bucket *next = node->next;
      free(node->value);
      free(node);
      node = next;
    }

    free(map->buckets[i].value);
  }
  map->capicity = INIT_CAPICITY;
  free(map->buckets);
  map->len = 0;
}
