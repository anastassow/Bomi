#include "hashMap.h"
#include <stdio.h>
#include <stdlib.h>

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
}

HashMap* map_get(const HashMap* m, const char* key) {}