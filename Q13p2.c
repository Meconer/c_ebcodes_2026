#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stddef.h>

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

static void strip_eol(char *s)
{
    size_t n = strlen(s);
    while (n > 0 && (s[n - 1] == '\n' || s[n - 1] == '\r'))
    {
        s[--n] = '\0';
    }
}

static void get_ints(char *s, int *res)
{
    char *p = s;
    res[0] = atoi(p);
    p = strchr(p, ':') + 1;
    res[1] = atoi(p);
    p = strchr(p, ':') + 1;
    res[2] = atoi(p);
}

static void get_dirs(char *s, Dir *dirs)
{
    const char *p = s;
    for (size_t i = 0; i < 3; i++)
    {
        dirs[i] = (strncmp(p, "CCW", 3) == 0) ? DIR_CCW : DIR_CW;
        const char *colon = strchr(p, ':');
        p = colon ? colon + 1 : "";
    }
}

static Clock *parse_sections(const char *path, size_t *out_count)
{
    FILE *fp = fopen(path, "r");
    if (!fp)
        return NULL;

    Clock *clocks = NULL;
    size_t clock_count = 0;

    char lines[4][1024] = {0};
    int have = 0;

    char *line = NULL;
    size_t cap = 0;

    while (getline(&line, &cap, fp) != -1)
    {
        strip_eol(line);
        if (line[0] == '\0')
        {
            if (have == 0)
                continue;
        }
        /* Spara raden i rätt slot baserat på prefix */
        int slot = -1;
        if (strncmp(line, "hands ", 6) == 0)
            slot = 0;
        else if (strncmp(line, "direction ", 10) == 0)
            slot = 1;
        else if (strncmp(line, "current ", 8) == 0)
            slot = 2;
        else if (strncmp(line, "move ", 5) == 0)
            slot = 3;

        if (slot >= 0)
        {
            strcpy(lines[slot], line);
            have |= (1 << slot);
        }

        if (have == 0xF)
        {
            int hands[3];
            Dir dirs[3];
            int currents[3];
            int moves[3];

            get_ints(lines[0] + 6, hands);
            get_dirs(lines[1] + 10, dirs);
            get_ints(lines[2] + 8, currents);
            get_ints(lines[3] + 5, moves);

            Clock *tmp = realloc(clocks, (clock_count + 1) * sizeof(*tmp));
            if (!tmp)
            {
                free(clocks);
                free(line);
                fclose(fp);
                return NULL;
            }
            clocks = tmp;
            Clock *c = &clocks[clock_count];
            *c = (Clock){0};
            for (int i = 0; i < 3; i++)
            {
                c->hand_states[i].hand = hands[i];
                c->hand_states[i].dir = dirs[i];
                c->hand_states[i].current = currents[i];
                c->hand_states[i].move = moves[i];
            }
            have = 0;
            clock_count++;
        }
    }

    *out_count = clock_count;
    return clocks;
}

int had_meeting(int bef1, int bef2, int aft1, int aft2, int common, Dir dir_1, Dir dir_2)
{
    while (bef1 < 0 || aft1 < 0)
    {
        bef1 += common;
        aft1 += common;
    }
    while (bef2 < 0 || aft2 < 0)
    {
        bef2 += common;
        aft2 += common;
    }
    if (bef1 % common == bef2 % common)
    {
        return 0;
    }
    if (dir_1 == DIR_CW)
    {
        if (dir_2 == DIR_CCW)
        {
            if (bef1 < bef2 && aft1 > aft2 ||
                bef1 > bef2 && aft1 < aft2)
            {
                return 1;
            }
        }
        else
        {
            // dir_2 == DIR_CW
            if (bef1 < bef2 && aft1 > aft2 ||
                bef1 > bef2 && aft1 < aft2)
            {
                return 1;
            }
        }
    }
    else
    {
        // dir_1 == DIR_CCW
        if (dir_2 == DIR_CCW)
        {
            if (bef1 < bef2 && aft1 > aft2 ||
                bef1 > bef2 && aft1 < aft2)
            {
                return 1;
            }
        }
        else
        {
            // dir_2 == DIR_CW
            if (bef1 < bef2 && aft1 > aft2 ||
                bef1 > bef2 && aft1 < aft2)
            {
                return 1;
            }
        }
    }
    if (aft1 % common == aft2 % common)
        return 1;

    return 0;
}

int calibrate(Clock *clock)
{

    int common_d = 1;
    for (int i = 0; i < 3; i++)
    {
        common_d *= clock->hand_states[i].hand;
    }
    for (int i = 0; i < 3; i++)
    {
        clock->hand_states[i].current = clock->hand_states[i].current * common_d / clock->hand_states[i].hand;
        clock->hand_states[i].hand = common_d / clock->hand_states[i].hand;
    }
    int moves_left = 1;
    int meetings = 0;
    while (moves_left)
    {
        moves_left = 0;
        int next[3] = {0};
        // Calculate next positions for each clock
        for (int i = 0; i < 3; i++)
        {
            if (clock->hand_states[i].move > 0)
            {
                moves_left = 1;
                int delta = (clock->hand_states[i].dir == DIR_CW)
                                ? clock->hand_states[i].hand
                                : -clock->hand_states[i].hand;
                next[i] = clock->hand_states[i].current + delta;
            }
            else
            {
                clock->hand_states[i].dir = DIR_STOPPED;
                next[i] = clock->hand_states[i].current;
            }
        }
        for (int i = 0; i < 3; i++)
        {
            printf("Clock %d - %d -> %d\n", i, clock->hand_states[i].current, next[i]);
        }
        for (int i = 0; i < 2; i++)
        {
            for (int j = i + 1; j < 3; j++)
            {
                // Find out if hands have been crossed
                int before1 = clock->hand_states[i].current;
                int before2 = clock->hand_states[j].current;
                int after1 = next[i];
                int after2 = next[j];
                int meeting = had_meeting(before1, before2, after1, after2, common_d, clock->hand_states[i].dir, clock->hand_states[j].dir);
                if (meeting > 0)
                {
                    printf("Meeting %d and %d\n", i, j);
                    meetings += meeting;
                }
            }
        }
        for (int i = 0; i < 3; i++)
        {
            clock->hand_states[i].current = (next[i] + common_d) % common_d;
            if (clock->hand_states[i].move > 0)
            {
                clock->hand_states[i].move--;
            }
        }
    }
}

int main(void)
{
    const char *path = "test_input.txt";
    size_t clock_count = 0;

    Clock *clocks = parse_sections(path, &clock_count);

    if (!clocks)
    {
        fprintf(stderr, "Kunde inte läsa %s\n", path);
        return 1;
    }

    for (size_t idx = 0; idx < clock_count; idx++)
    {

        int common_d = 1;
        for (int i = 0; i < 3; i++)
        {
            common_d *= clocks[idx].hand_states[i].hand;
        }
        for (int i = 0; i < 3; i++)
        {
            clocks[idx].hand_states[i].current = clocks[idx].hand_states[i].current * common_d / clocks[idx].hand_states[i].hand;
            clocks[idx].hand_states[i].hand = common_d / clocks[idx].hand_states[i].hand;
        }
        int moves_left = 1;
        int next[3] = {0};
        for (int i = 0; i < 3; i++)
        {
            next[i] = clocks[idx].hand_states[i].current;
        }
    }

    for (size_t idx = 0; idx < clock_count; idx++)
    {
        Clock *s = &clocks[idx];

        for (size_t j = 0; j < 3; j++)
        {
            const char *d = (s->hand_states[j].dir == DIR_CW) ? "CW" : "CCW";
            printf("  hjul %zu: hand=%d dir=%s cur=%d move=%d\n",
                   j, s->hand_states[j].hand, d, s->hand_states[j].current, s->hand_states[j].move);
        }
    }

    // printf("Cal value: %d\n", meetings);

    // clock_list_free(&list);
    return 0;
}
