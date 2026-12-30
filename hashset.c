#include <stdlib.h>
#include <string.h>
#include "hashset.h"

static uint64_t hash_state(const ClockState *s)
{
    uint64_t h = 14695981039346656037ULL; /* FNV-1a 64-bit */
    const uint8_t *p = (const uint8_t *)s;
    for (size_t i = 0; i < sizeof(*s); i++)
    {
        h ^= p[i];
        h *= 1099511628211ULL;
    }
    return h;
}

static bool state_eq(const ClockState *a, const ClockState *b)
{
    return memcmp(a, b, sizeof(*a)) == 0;
}

static bool stateset_grow(StateSet *set)
{
    size_t new_cap = set->cap ? set->cap * 2 : 1024;
    ClockState *new_slots = calloc(new_cap, sizeof(*new_slots));
    uint8_t *new_used = calloc(new_cap, sizeof(*new_used));
    if (!new_slots || !new_used)
    {
        free(new_slots);
        free(new_used);
        return false;
    }

    size_t mask = new_cap - 1;
    for (size_t i = 0; i < set->cap; i++)
    {
        if (!set->used[i])
            continue;
        size_t idx = (size_t)hash_state(&set->slots[i]) & mask;
        while (new_used[idx])
            idx = (idx + 1) & mask;
        new_slots[idx] = set->slots[i];
        new_used[idx] = 1;
    }

    free(set->slots);
    free(set->used);
    set->slots = new_slots;
    set->used = new_used;
    set->cap = new_cap;
    return true;
}

bool stateset_insert(StateSet *set, const ClockState *state)
{
    if ((set->len + 1) * 10 >= set->cap * 7)
    { /* ~70% beläggning */
        if (!stateset_grow(set))
            return false;
    }

    size_t mask = set->cap - 1;
    size_t idx = (size_t)hash_state(state) & mask;
    while (set->used[idx])
    {
        if (state_eq(&set->slots[idx], state))
        {
            return false; /* cykel hittad */
        }
        idx = (idx + 1) & mask;
    }

    set->slots[idx] = *state;
    set->used[idx] = 1;
    set->len++;
    return true;
}