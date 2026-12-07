#include <stdio.h>

#include "cacheManager.h"

// buffer that reader gives to cache
static unsigned char dummy_buf0[CACHE_BLOCK_SIZE];
static unsigned char dummy_buf1[CACHE_BLOCK_SIZE];

static struct cache c;

// a callback once request is completed
void reader_on_done(struct cache_req *req)
{
    printf("done: %d\n", req->block_id);
}

int main(void)
{
    if (cache_init(&c) != 0)
        return 1;

    struct cache_req r0 = {.block_id = 0, .dst = dummy_buf0, .done = reader_on_done};
    struct cache_req r1 = {.block_id = 1, .dst = dummy_buf1, .done = reader_on_done};

    cache_register_req(&c, &r0);
    cache_register_req(&c, &r1);

    while (c.n_pending > 0)
    {
        cache_poll(&c);
    }

    fwrite(dummy_buf0, 1, sizeof dummy_buf0, stdout);
    printf("\n");
    fwrite(dummy_buf1, 1, sizeof dummy_buf1, stdout);

    return 0;
}