#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "cache.h"

// reserves a slot for block_id and marks it as loaded
static int load(struct cache *c, int block_id)
{
    int slot_id = cache_reserve_slot(c, block_id);
    if (slot_id != -1)
        cache_mark_loaded(c, slot_id);
    return slot_id;
}

static int has_block(struct cache *c, int block_id)
{
    for (int i = 0; i < c->n_slots; i++)
    {
        if (c->slots[i].state == SLOT_VALID && c->slots[i].block_id == block_id)
            return 1;
    }
    return 0;
}

int main(void)
{
    struct cache c;

    // node 1 holds block 1 and 2. block 1 has to stay until it is sent to node 2,
    // while node 1 loads block 3.
    cache_init(&c, 2);
    load(&c, 1);
    load(&c, 2);

    int slot_1 = cache_lock_slot(&c, 1);
    assert(slot_1 != -1);

    assert(load(&c, 3) != -1);
    assert(has_block(&c, 1));
    assert(has_block(&c, 3));
    assert(!has_block(&c, 2));

    // the last unlocked slot cannot be locked
    assert(cache_lock_slot(&c, 3) == -1);

    // a slot can be locked twice; it stays until both unlock it
    assert(cache_lock_slot(&c, 1) == slot_1);
    cache_unlock_slot(&c, slot_1);
    assert(load(&c, 4) != -1);
    assert(has_block(&c, 1));

    // once sent, block 1 can be evicted
    cache_unlock_slot(&c, slot_1);
    assert(load(&c, 5) != -1);
    assert(load(&c, 6) != -1);
    assert(!has_block(&c, 1));

    // blocks not cached or still loading cannot be locked
    assert(cache_lock_slot(&c, 1) == -1);
    int slot_7 = cache_reserve_slot(&c, 7);
    assert(slot_7 != -1);
    assert(cache_lock_slot(&c, 7) == -1);
    cache_destroy(&c);

    // several slots can be locked for one request
    cache_init(&c, 4);
    load(&c, 1);
    load(&c, 2);
    load(&c, 3);
    assert(cache_lock_slot(&c, 1) != -1);
    assert(cache_lock_slot(&c, 2) != -1);
    assert(cache_lock_slot(&c, 3) != -1);
    assert(load(&c, 4) != -1);
    assert(load(&c, 5) != -1);
    assert(has_block(&c, 1) && has_block(&c, 2) && has_block(&c, 3));
    cache_destroy(&c);

    // a peer reads a cached block without changing hit/miss counts
    cache_init(&c, 2);
    int slot_8 = cache_reserve_slot(&c, 8);
    memset(cache_slot_data(&c, slot_8), 'x', SLOT_SIZE);
    unsigned char buf[SLOT_SIZE];
    assert(cache_read_block(&c, 8, buf) == -1);
    cache_mark_loaded(&c, slot_8);
    assert(cache_read_block(&c, 8, buf) == 0);
    assert(buf[0] == 'x' && buf[SLOT_SIZE - 1] == 'x');
    assert(cache_read_block(&c, 9, buf) == -1);
    assert(c.n_hit == 0 && c.n_miss == 0);
    cache_destroy(&c);

    printf("cache lock test passed\n");
    return 0;
}
