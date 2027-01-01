#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct
{
    uint64_t data; // anpassa efter din State-nyckel
} Key;

typedef struct
{
    Key key;
    size_t value;
    bool occupied;
} Entry;

typedef struct
{
    Entry *entries;
    size_t cap;
    size_t len;
} HashMap;

bool hashmap_init(HashMap *m, size_t initial_cap);
void hashmap_free(HashMap *m);
bool hashmap_get(const HashMap *m, Key key, size_t *out_value);
bool hashmap_put(HashMap *m, Key key, size_t value); // uppdaterar om nyckeln finns