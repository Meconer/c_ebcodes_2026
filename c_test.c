#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef enum
{
    DIR_CW,
    DIR_CCW,
    DIR_STOPPED
} Dir;

static void get_ints(char *s, int *res)
{
    char *p = s;
    res[0] = atoi(p);
    p = strchr(p, ':') + 1;
    res[1] = atoi(p);
    p = strchr(p, ':') + 1;
    res[2] = atoi(p);
}

static void get_dirs(const char *s, Dir *dirs)
{
    const char *p = s;
    for (size_t i = 0; i < 3; i++)
    {
        dirs[i] = (strncmp(p, "CCW", 3) == 0) ? DIR_CCW : DIR_CW;
        const char *colon = strchr(p, ':');
        p = colon ? colon + 1 : "";
    }
}

int main()
{
    int res[3];
    get_ints("12:34:56", res);
    Dir dirs[3];
    get_dirs("CCW:CW:CW", dirs);
    for (int i = 0; i < 3; i++)
    {
        printf("i: %d - %d\n", i, res[i]);
        switch (dirs[i])
        {
        case DIR_CCW:
            printf("CCW\n");
            break;
        case DIR_CW:
            printf("CW\n");
            break;

        default:
            break;
        }
    }
}