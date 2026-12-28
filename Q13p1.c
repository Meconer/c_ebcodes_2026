#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef enum
{
    DIR_CW,
    DIR_CCW,
    DIR_STOPPED
} Dir;

typedef struct
{
    int hands[3];
    Dir dir[3];
    int current[3];
    int move[3];
} PortalClock;

typedef struct
{
    int hand;
    Dir dir;
    int current;
    int move;
} Clock;

static void strip_eol(char *s)
{
    size_t n = strlen(s);
    while (n > 0 && (s[n - 1] == '\n' || s[n - 1] == '\r'))
    {
        s[--n] = '\0';
    }
}

static int parse_dirs(const char *spec, Dir out[3])
{
    char buf[64];
    if (strlen(spec) >= sizeof(buf))
        return -1;
    strcpy(buf, spec);

    char *tok = strtok(buf, ":");
    for (int i = 0; i < 3; i++)
    {
        if (!tok)
            return -1;
        if (strcmp(tok, "CW") == 0)
            out[i] = DIR_CW;
        else if (strcmp(tok, "CCW") == 0)
            out[i] = DIR_CCW;
        else
            return -1;
        tok = strtok(NULL, ":");
    }
    return tok ? -1 : 0;
}

static int parse_input(const char *path, PortalClock *out)
{
    FILE *fp = fopen(path, "r");
    if (!fp)
    {
        perror("fopen");
        return -1;
    }

    char *line = NULL;
    size_t cap = 0;
    int seen = 0;

    while (getline(&line, &cap, fp) != -1)
    {
        strip_eol(line);
        if (line[0] == '\0')
            continue;

        if (strncmp(line, "hands ", 6) == 0)
        {
            if (sscanf(line + 6, "%d:%d:%d", &out->hands[0], &out->hands[1], &out->hands[2]) == 3)
                seen |= 1;
        }
        else if (strncmp(line, "direction ", 10) == 0)
        {
            if (parse_dirs(line + 10, out->dir) == 0)
                seen |= 2;
        }
        else if (strncmp(line, "current ", 8) == 0)
        {
            if (sscanf(line + 8, "%d:%d:%d", &out->current[0], &out->current[1], &out->current[2]) == 3)
                seen |= 4;
        }
        else if (strncmp(line, "move ", 5) == 0)
        {
            if (sscanf(line + 5, "%d:%d:%d", &out->move[0], &out->move[1], &out->move[2]) == 3)
                seen |= 8;
        }
    }

    free(line);
    fclose(fp);
    return (seen == 0xF) ? 0 : -1;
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

int main(void)
{
    PortalClock input = {0};
    parse_input("input.txt", &input);
    Clock clocks[3] = {0};
    for (int i = 0; i < 3; i++)
    {
        clocks[i].hand = input.hands[i];
        clocks[i].dir = input.dir[i];
        clocks[i].current = input.current[i];
        clocks[i].move = input.move[i];
    }
    int common_d = 1;
    for (int i = 0; i < 3; i++)
    {
        common_d *= clocks[i].hand;
    }
    for (int i = 0; i < 3; i++)
    {
        clocks[i].current = clocks[i].current * common_d / clocks[i].hand;
        clocks[i].hand = common_d / clocks[i].hand;
    }
    int moves_left = 1;
    int next[3] = {0};
    for (int i = 0; i < 3; i++)
    {
        next[i] = clocks[i].current;
    }
    int meetings = 0;
    while (moves_left)
    {
        moves_left = 0;
        // Calculate next positions for each clock
        for (int i = 0; i < 3; i++)
        {
            if (clocks[i].move > 0)
            {
                moves_left = 1;
                int delta = (clocks[i].dir == DIR_CW) ? clocks[i].hand : -clocks[i].hand;
                next[i] = clocks[i].current + delta;
            }
            else
            {
                clocks[i].dir = DIR_STOPPED;
                next[i] = clocks[i].current;
            }
        }
        for (int i = 0; i < 3; i++)
        {
            printf("Clock %d - %d -> %d\n", i, clocks[i].current, next[i]);
        }
        for (int i = 0; i < 2; i++)
        {
            for (int j = i + 1; j < 3; j++)
            {
                // Find out if hands have been crossed
                int before1 = clocks[i].current;
                int before2 = clocks[j].current;
                int after1 = next[i];
                int after2 = next[j];
                int meeting = had_meeting(before1, before2, after1, after2, common_d, clocks[i].dir, clocks[j].dir);
                if (meeting > 0)
                {
                    printf("Meeting %d and %d\n", i, j);
                    meetings += meeting;
                }
            }
        }
        printf("\n");
        for (int i = 0; i < 3; i++)
        {
            clocks[i].current = (next[i] + common_d) % common_d;
            if (clocks[i].move > 0)
            {
                clocks[i].move--;
            }
        }
    }

    printf("Cal value: %d\n", meetings);

    parse_input("input.txt", &input);
    return 0;
}
