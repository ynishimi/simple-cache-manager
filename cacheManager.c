#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include "cacheManager.h"

// populate cache with some data
int cache_init(struct cache *c, const char *path)
{
    c->fd = open(path, O_RDONLY);
    if (c->fd < 0)
        return 1;
    return 0;
};

// fetches and update cache entry
const unsigned char *cache_fetch(struct cache *c, int req_block_id)
{
    // here we just fill the data with new a block it finds
    // do we actually need to store data every single time?
    for (int i = 0; i < CACHE_NUM_SLOTS; i++)
    {
        if (!c->slots[i].used)
        {
            if (pread(c->fd, c->slots[i].data, CACHE_BLOCK_SIZE, (off_t)req_block_id * CACHE_BLOCK_SIZE) < 0)
                return NULL;
            printf("block id %d fetched. slot : %d\n", req_block_id, i);
            c->slots[i].used = 1;
            c->slots[i].block_id = req_block_id;
            return c->slots[i].data;
        }
    }
    // todo: what if the cache is fully occupied?
    printf("err!\n");
    return NULL;
}

// obtain cache with block id
// if cache is alredy available, just return the cache; if not, fetch it
const unsigned char *cache_get(struct cache *c, int req_block_id)
{
    // search slot that already has requested block
    for (int i = 0; i < CACHE_NUM_SLOTS; i++)
    {
        if (c->slots[i].used && c->slots[i].block_id == req_block_id)
        {
            // hit; return
            printf("block id %d already available. slot : %d\n", req_block_id, i);
            return c->slots[i].data;
        }
    }
    // miss; fetch and store cache
    return cache_fetch(c, req_block_id);
};