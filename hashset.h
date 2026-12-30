#ifndef HASHSET_H
#define HASHSET_H

#include <stdint.h>
#include "types.h"

typedef struct
{
    HandKey hands[3];
    Dir dir[3];
} ClockState;

typedef struct
{
    ClockState *slots;
    size_t cap; /* alltid en 2-potens */
    size_t len;
    uint8_t *used; /* 0 = tom, 1 = upptagen */
} StateSet;

bool stateset_insert(StateSet *set, const ClockState *state);

#endif