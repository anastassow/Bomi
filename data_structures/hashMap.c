#include "hashMap.h"
#include <stdio.h>
#include <stdlib.h>
#include <strings.h>

#define INITIAL_CAPACITY 10;

#include <sys/_types/_size_t.h>

typedef struct Entry {
    const char* key;
    uint64_t    hash;
    void*       value;
    struct Entry* next;
} Entry;

struct HashMap {
    Entry** buckets;
    size_t  capacity;
    size_t  used;
};

static uint64_t hash(const char* key);
static void     grow(HashMap* m);

static uint64_t hash(const char* key) {
    uint64_t h = 14695981039346656037u;
    for (; *key; key++) {
        h ^= (unsigned char)*key;
        h *= 1099511628211u;
    }
    return h;
}

static void grow(HashMap* m) {
    size_t  new_capacity = m->capacity * 2;
    Entry** new_buckets  = calloc(new_capacity, sizeof(Entry*));
    if (!new_buckets) {
        printf("Out of memory\n");
        exit(1);
    }

    for (size_t i = 0; i < m->capacity; i++) {
        Entry* e = m->buckets[i];
        while (e) {
            Entry* next = e->next;
            size_t b    = e->hash & (new_capacity - 1);
            e->next        = new_buckets[b];
            new_buckets[b] = e;
            e = next;
        }
    }

    free(m->buckets);
    m->buckets  = new_buckets;
    m->capacity = new_capacity;
}


HashMap* new_map(void) {
    HashMap* m = malloc(sizeof(HashMap));
    if (!m) {
        printf("Out of memory\n");
        exit(1);
    }
    m->capacity = INITIAL_CAPACITY;
    m->used = 0;
    m->buckets = calloc(m->capacity, sizeof(Entry*));
    if (!m->buckets) {
        free(m);
        printf("Out of memory\n");
        exit(1);
    }

    return m;
}

void* map_put(HashMap* m, const char* key, void* value) {
    uint64_t h = hash(key);
    size_t i = h & (m->capacity - 1);
    m->buckets[i];

    for (Entry* e = m->buckets[i]; e; e = e->next) {
        if (e->hash == h && strcmp(e->key, key) == 0)
            return e->value;
    }

    if ((m->used + 1) * 4 > m->capacity * 3) {
        grow(m);
        i = h & (m->capacity - 1);
    }

    Entry* e = malloc(sizeof(Entry));
    if (!e) {
        printf("Out of memory\n");
        exit(1);
    }
    e->key   = key;
    e->hash  = h;
    e->value = value;
    e->next  = m->buckets[i];
    m->buckets[i] = e;
    m->used++;

    return NULL;
}

void* map_get(const HashMap* m, const char* key) {
    uint64_t h = hash(key);
    size_t i = h & (m->capacity - 1);

    for (Entry* e = m->buckets[i]; e; e = e->next) {
        if (e->hash == h && strcmp(e->key, key) == 0)
            return e->value;
    }

    return NULL;
}

void map_free(HashMap* m) {
    if (!m) return;

    for (size_t i = 0; i < m->capacity; i++) {
        Entry* e = m->buckets[i];
        while (e) {
            Entry* next = e->next;
            free(e);
            e = next;
        }
    }
    free(m->buckets);
    free(m);
}