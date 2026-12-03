#include <stdint.h>

#define CACHE_BLOCK_SIZE 4096 // 4KB
#define CACHE_NUM_SLOTS 4

struct cache_slot
{
    int used;
    int block_id;
    unsigned char data[CACHE_BLOCK_SIZE];
};

struct cache
{
    int fd;
    struct cache_slot slots[CACHE_NUM_SLOTS];
};

// populate cache with some data
int cache_init(struct cache *c, const char *path);

// obtain cache with block id
const unsigned char *cache_get(struct cache *c, int block_id);
