#include <stdio.h>

#include "provider.h"

// buffer that reader gives to provider
static unsigned char dummy_buf0[CACHE_BLOCK_SIZE];
static unsigned char dummy_buf1[CACHE_BLOCK_SIZE];

static struct provider p;

// a callback once request is completed
void reader_on_done(struct provider_req *req)
{
    printf("done: %d\n", req->block_id);
}

int main(void)
{
    // if (provider_init(&p) != 0)
    if (provider_fake_init(&p, "test.dat") != 0)
        return 1;

    struct provider_req r0 = {.block_id = 0, .dst = dummy_buf0, .done = reader_on_done};
    struct provider_req r1 = {.block_id = 1, .dst = dummy_buf1, .done = reader_on_done};

    provider_register_req(&p, &r0);
    provider_register_req(&p, &r1);

    while (p.n_pending > 0)
    {
        provider_poll(&p);
    }

    fwrite(dummy_buf0, 1, sizeof dummy_buf0, stdout);
    printf("\n");
    fwrite(dummy_buf1, 1, sizeof dummy_buf1, stdout);

    provider_destroy(&p);

    return 0;
}