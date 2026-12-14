#pragma once

#include <assert.h>

#include "block.h"

#define CACHE_NUM_SLOTS 2

static_assert(CACHE_NUM_SLOTS > 0, "Cache must have 1 slot");

enum slot_state
{
    SLOT_NONVALID,
    SLOT_RESERVED,
    SLOT_VALID,
};

struct cache_slot
{
    enum slot_state state;
    int block_id;
    // number of provider requests using this slot; a slot with pins > 0 is never evicted
    // todo: do we need this?
    // int pins;
    unsigned char data[SLOT_SIZE];
};

struct cache
{
    // todo: make it an intrusive linked list?
    struct cache_slot slots[CACHE_NUM_SLOTS];
    // todo: next victim?
    // int next_victim;
};

int cache_init(struct cache *c);
void cache_destroy(struct cache *c);
// hit: returns the slot index. miss (or still loading): -1
int cache_load_req(struct cache *c, int block_id);

// reserves a slot for block_id, evicting if needed. -1 if no slot can be given now
int cache_reserve_slot(struct cache *c, int block_id);

// todo: remove pointer function?
// todo: what is this
unsigned char *cache_slot_data(struct cache *c, int slot);

void cache_mark_loaded(struct cache *c, int slot);

void cache_release_slot(struct cache *c, int slot);

// The cache does the following:
// - has a data structure to hold cached data
// - finds free data slots and notifies them to provider
// - evicts unused data if needed
