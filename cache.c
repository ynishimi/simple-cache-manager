#include <string.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>

#include "cache.h"

int cache_init(struct cache *c, int n_slots)
{
    memset(c, 0, sizeof(*c));
    if (n_slots <= 0)
        return -1;

    c->slots = calloc((size_t)n_slots, sizeof(*c->slots));
    if (c->slots == NULL)
        return -1;

    c->n_slots = n_slots;
    return 0;
}

void cache_destroy(struct cache *c)
{
    free(c->slots);
}

int cache_locate(struct cache *c, int block_id)
{
    for (int slot_id = 0; slot_id < c->n_slots; slot_id++)
    {
        struct cache_slot *slot = &c->slots[slot_id];
        if (slot->state == SLOT_VALID && slot->block_id == block_id)
        {
            // hit
            c->n_hit++;
            return slot_id;
        }
    }
    // miss
    c->n_miss++;

    return -1;
}

int cache_reserve_slot(struct cache *c, int block_id)
{
    int slot_id = -1;
    for (int i = 0; i < c->n_slots; i++)
    {
        if (c->slots[i].state == SLOT_NONVALID)
        {
            slot_id = i;
            break;
        }
    }

    if (slot_id == -1)
    {
        for (int i = 0; i < c->n_slots; i++)
        {
            // fix: this is a stupid eviction algorithm that clears a first valid slot it finds first
            // locked slots are skipped so that blocks still needed by others survive
            if (c->slots[i].state == SLOT_VALID && c->slots[i].n_locks == 0)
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

int cache_read_block(struct cache *c, int block_id, unsigned char *dst)
{
    for (int i = 0; i < c->n_slots; i++)
    {
        struct cache_slot *slot = &c->slots[i];
        if (slot->state == SLOT_VALID && slot->block_id == block_id)
        {
            memcpy(dst, slot->data, sizeof(slot->data));
            return 0;
        }
    }
    return -1;
}

int cache_lock_slot(struct cache *c, int block_id)
{
    int slot_id = -1;
    int n_locked = 0;
    for (int i = 0; i < c->n_slots; i++)
    {
        if (c->slots[i].n_locks > 0)
            n_locked++;
        if (c->slots[i].state == SLOT_VALID && c->slots[i].block_id == block_id)
            slot_id = i;
    }

    // block is not cached
    if (slot_id == -1)
        return -1;

    // keeps at least one slot unlocked so that the provider can load new blocks
    if (c->slots[slot_id].n_locks == 0 && n_locked == c->n_slots - 1)
        return -1;

    c->slots[slot_id].n_locks++;
    return slot_id;
}

void cache_unlock_slot(struct cache *c, int slot_id)
{
    if (c->slots[slot_id].n_locks > 0)
        c->slots[slot_id].n_locks--;
}
