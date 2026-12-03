#include <stdio.h>

#include "cacheManager.h"

static struct cache c;

int main(void)
{
    const char *path = "test.dat";

    // allocate memory
    if (cache_init(&c, path) != 0)
        return 1;

    cache_get(&c, 0);
    cache_get(&c, 0);
    cache_get(&c, 12);
    cache_get(&c, 12);
    cache_get(&c, 7);
    cache_get(&c, 7);
    cache_get(&c, 11);
    cache_get(&c, 11);

    cache_get(&c, 2);

    return 0;
}