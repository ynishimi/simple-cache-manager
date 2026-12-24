#pragma once

#include "block.h"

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
    // how many times this slot is pinned
    int pins;
    unsigned char data[SLOT_SIZE];
};

struct cache
{
    // todo: make it an intrusive linked list?
    struct cache_slot *slots;
    int n_slots;

    // for testing purpose
    int n_hit;
    int n_miss;
};

int cache_init(struct cache *c, int n_slots);
void cache_destroy(struct cache *c);
int cache_locate(struct cache *c, int block_id);

int cache_reserve_slot(struct cache *c, int block_id);

unsigned char *cache_slot_data(struct cache *c, int slot);

void cache_mark_loaded(struct cache *c, int slot);

void cache_release_slot(struct cache *c, int slot);

// copies the block into dst; returns -1 if the block is not cached
int cache_read_block(struct cache *c, int block_id, unsigned char *dst);

// pinned slots are not evicted, e.g. while the block is still being sent to a peer.
// returns the slot holding block_id, or -1 if it is not cached or if pinning it
// would leave no unpinned slot. a slot can be pinned more than once.
int cache_pin_slot(struct cache *c, int block_id);

void cache_unpin_slot(struct cache *c, int slot);

// The cache does the following:
// - has a data structure to hold cached data
// - finds free data slots and notifies them to provider
// - evicts unused data if needed
