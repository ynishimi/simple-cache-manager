#include <string.h>
#include <unistd.h>

#include "cache.h"

int cache_init(struct cache *c)
{
    memset(c, 0, sizeof(*c));
    return 0;
}

void cache_destroy(struct cache *c)
{
}

int cache_load_req(struct cache *c, int block_id)
{
    for (int slot_id = 0; slot_id < CACHE_NUM_SLOTS; slot_id++)
    {
        struct cache_slot *slot = &c->slots[slot_id];
        if (slot->state == SLOT_VALID && slot->block_id == block_id)
        {
            // hit
            return slot_id;
        }
    }
    // miss
    return -1;
}

int cache_reserve_slot(struct cache *c, int block_id)
{
    int slot_id = -1;
    for (int i = 0; i < CACHE_NUM_SLOTS; i++)
    {
        if (c->slots[i].state == SLOT_NONVALID)
        {
            slot_id = i;
            break;
        }
    }

    // evicting any VALID slot is safe: the provider copies a slot to dst in the same poll it becomes VALID
    if (slot_id == -1)
    {
        for (int i = 0; i < CACHE_NUM_SLOTS; i++)
        {
            // fix: this is a stupid eviction algorithm that clears a first valid slot it finds first
            if (c->slots[i].state == SLOT_VALID)
            {
                cache_release_slot(c, i);
                slot_id = i;
                break;
            }
        }
    }

    // no slot available
    if (slot_id == -1)
        return -1;

    c->slots[slot_id].state = SLOT_RESERVED;
    c->slots[slot_id].block_id = block_id;
    return slot_id;
}

unsigned char *cache_slot_data(struct cache *c, int slot_id)
{
    return c->slots[slot_id].data;
}

void cache_mark_loaded(struct cache *c, int slot_id)
{
    c->slots[slot_id].state = SLOT_VALID;
}

void cache_release_slot(struct cache *c, int slot_id)
{
    c->slots[slot_id].state = SLOT_NONVALID;
}

// void cache_poll(struct cache *c);

// // load

// int cache_register_load_req(struct cache *c, struct cache_load_req *req);

// // cache reports cache hit or miss
// int cache_send_block();

// // store

// int cache_register_store_req(struct cache *c, struct cache_store_req *req);

// // cache stores new block in its slot(s)
// int cache_store_block();
