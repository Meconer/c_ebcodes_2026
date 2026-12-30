#ifndef TYPES_H
#define TYPES_H
#define _POSIX_C_SOURCE 200809L
#include <stddef.h>
#include <stdbool.h>

typedef enum
{
    DIR_CW,
    DIR_CCW,
    DIR_STOPPED
} Dir;

typedef struct
{
    int hand;
    Dir dir;
    int current;
    int move;
} HandState;

typedef struct
{
    HandState hand_states[3];
} Clock;

typedef struct
{
    int current;
    Dir dir;
} HandKey;

#endif