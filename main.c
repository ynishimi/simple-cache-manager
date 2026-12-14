#include <stdio.h>

#include "block.h"
#include "provider.h"

// buffer that reader gives to provider
static unsigned char dummy_buf0[SLOT_SIZE];
static unsigned char dummy_buf1[SLOT_SIZE];
static unsigned char dummy_buf2[SLOT_SIZE];

static struct provider p;
static struct cache c;

// a callback once request is completed
void reader_on_done(struct provider_req *req)
{
    printf("done: %d\n", req->block_id);
}

int main(void)
{
    if (cache_init(&c, 2) != 0)
        return 1;

    // if (provider_init(&p) != 0)
    if (provider_fake_init(&p, &c, "test.dat") != 0)
        return 1;

    // reader requests data
    struct provider_req r0 = {.block_id = 0, .off = 0, .len = SLOT_SIZE, .dst = dummy_buf0, .state = REQ_NEW, .slot = -1};
    struct provider_req r1 = {.block_id = 1, .off = 2, .len = 4, .dst = dummy_buf1, .state = REQ_NEW, .slot = -1};
    struct provider_req r2 = {.block_id = 2, .off = 0, .len = 4, .dst = dummy_buf2, .state = REQ_NEW, .slot = -1};

    provider_register_req(&p, &r0);
    provider_register_req(&p, &r1);
    provider_register_req(&p, &r2);

    while (p.n_pending > 0)
    {
        provider_poll(&p);
    }

    fwrite(dummy_buf0, 1, r0.len, stdout);
    printf("\n");
    fwrite(dummy_buf1, 1, r1.len, stdout);
    printf("\n");
    fwrite(dummy_buf2, 1, r2.len, stdout);
    printf("\n");
    printf("hit=%d miss=%d\n", c.n_hit, c.n_miss);

    // reader requests data again
    struct provider_req r0_1 = {.block_id = 0, .off = 0, .len = SLOT_SIZE, .dst = dummy_buf0, .state = REQ_NEW, .slot = -1};
    struct provider_req r1_1 = {.block_id = 1, .off = 0, .len = 4, .dst = dummy_buf1, .state = REQ_NEW, .slot = -1};
    struct provider_req r2_1 = {.block_id = 2, .off = 0, .len = 4, .dst = dummy_buf2, .state = REQ_NEW, .slot = -1};

    provider_register_req(&p, &r0_1);
    provider_register_req(&p, &r1_1);
    provider_register_req(&p, &r2_1);

    while (p.n_pending > 0)
    {
        provider_poll(&p);
    }
    printf("hit=%d miss=%d\n", c.n_hit, c.n_miss);

    provider_destroy(&p);
    cache_destroy(&c);

    return 0;
}