#include <stdint.h>

#define CACHE_BLOCK_SIZE 8
#define CACHE_NUM_SLOTS 4
#define PENDING_MAX 8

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
    // number of request that can be concurrently dispatched
    // todo: array is not good as we don't want to care about which place in array to put new req. should we use intrusive a linked list?
    struct cache_req *pending[PENDING_MAX];
    int n_pending;
};

// request by a reader
struct cache_req
{
    int block_id;
    unsigned char *dst;
    int sent;
    // notifies reader that the request has completed
    void (*done)(struct cache_req *req);
};

// response from the server
struct block_msg
{
    int block_id;
    unsigned char data[CACHE_BLOCK_SIZE];
};

// initialize cache
int cache_init(struct cache *c);

int cache_register_req(struct cache *c, struct cache_req *req);

void cache_poll(struct cache *c);