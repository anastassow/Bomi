#ifndef HASHMAP_H
#define HASHMAP_H

typedef struct HashMap HashMap;

HashMap* new_map(void);
void*    map_get(const HashMap* m, const char* key);
void*    map_put(HashMap* m, const char* key, void* value);
void     map_free(HashMap* m);

#endif
