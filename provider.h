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

struct provider
{
    int fd;
    struct cache_slot slots[CACHE_NUM_SLOTS];
    // number of request that can be concurrently dispatched
    // todo: array is not good as we don't want to care about which place in array to put new req. should we use intrusive a linked list?
    struct provider_req *pending[PENDING_MAX];
    int n_pending;
};

// request by a reader
struct provider_req
{
    int block_id;
    unsigned char *dst;
    int sent;
    // notifies reader that the request has completed
    void (*done)(struct provider_req *req);
};

// response from the server
struct block_msg
{
    int block_id;
    unsigned char data[CACHE_BLOCK_SIZE];
};

// initialize provider
int provider_fake_init(struct provider *p, const char *path);
int provider_init(struct provider *p);

int provider_register_req(struct provider *p, struct provider_req *req);

void provider_poll(struct provider *p);

void provider_destroy(struct provider *p);