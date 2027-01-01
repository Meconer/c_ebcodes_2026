#include "hashmap.h"
#include <stdlib.h>
#include <string.h>

static uint64_t fnv1a_key(Key key)
{
    const uint8_t *bytes = (const uint8_t *)&key;
    uint64_t hash = 14695981039346656037ULL;
    for (size_t i = 0; i < sizeof(key); i++)
    {
        hash ^= (uint64_t)bytes[i];
        hash *= 1099511628211ULL;
    }
    return hash;
}

static bool key_eq(Key a, Key b)
{
    return memcmp(&a, &b, sizeof(Key)) == 0;
}

static size_t next_pow2(size_t n)
{
    size_t cap = 16;
    while (cap < n)
    {
        if (cap > SIZE_MAX / 2)
        {
            return 0;
        }
        cap <<= 1;
    }
    return cap;
}

bool hashmap_init(HashMap *m, size_t initial_cap)
{
    if (!m)
    {
        return false;
    }
    size_t cap = next_pow2(initial_cap);
    if (cap == 0)
    {
        return false;
    }
    m->entries = calloc(cap, sizeof(Entry));
    if (!m->entries)
    {
        m->cap = 0;
        m->len = 0;
        return false;
    }
    m->cap = cap;
    m->len = 0;
    return true;
}

void hashmap_free(HashMap *m)
{
    if (!m)
    {
        return;
    }
    free(m->entries);
    m->entries = NULL;
    m->cap = 0;
    m->len = 0;
}

static size_t find_slot(const HashMap *m, Key key, bool *found)
{
    size_t mask = m->cap - 1;
    size_t idx = (size_t)fnv1a_key(key) & mask;

    for (size_t i = 0; i < m->cap; i++)
    {
        size_t slot = (idx + i) & mask;
        if (!m->entries[slot].occupied)
        {
            *found = false;
            return slot;
        }
        if (key_eq(m->entries[slot].key, key))
        {
            *found = true;
            return slot;
        }
    }
    *found = false;
    return mask;
}

bool hashmap_get(const HashMap *m, Key key, size_t *out_value)
{
    if (!m || !m->entries || m->cap == 0)
    {
        return false;
    }
    bool found = false;
    size_t slot = find_slot(m, key, &found);
    if (!found)
    {
        return false;
    }
    if (out_value)
    {
        *out_value = m->entries[slot].value;
    }
    return true;
}

static bool hashmap_rehash(HashMap *m, size_t new_cap)
{
    if (new_cap <= m->cap || new_cap > SIZE_MAX / sizeof(Entry))
    {
        return false;
    }
    Entry *new_entries = calloc(new_cap, sizeof(Entry));
    if (!new_entries)
    {
        return false;
    }

    size_t mask = new_cap - 1;
    for (size_t i = 0; i < m->cap; i++)
    {
        if (!m->entries[i].occupied)
        {
            continue;
        }
        size_t idx = (size_t)fnv1a_key(m->entries[i].key) & mask;
        while (new_entries[idx].occupied)
        {
            idx = (idx + 1) & mask;
        }
        new_entries[idx] = m->entries[i];
    }

    free(m->entries);
    m->entries = new_entries;
    m->cap = new_cap;
    return true;
}

bool hashmap_put(HashMap *m, Key key, size_t value)
{
    if (!m || !m->entries || m->cap == 0)
    {
        return false;
    }

    bool found = false;
    size_t slot = find_slot(m, key, &found);
    if (found)
    {
        m->entries[slot].value = value;
        return true;
    }

    if ((m->len + 1) * 10 >= m->cap * 7)
    {
        if (m->cap > SIZE_MAX / 2 || !hashmap_rehash(m, m->cap * 2))
        {
            return false;
        }
        slot = find_slot(m, key, &found);
    }

    m->entries[slot].key = key;
    m->entries[slot].value = value;
    m->entries[slot].occupied = true;
    m->len++;
    return true;
}