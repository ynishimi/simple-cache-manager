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
int cache_fetch(struct cache *c, struct cache_req *req)
{
    return (pread(c->fd, req->dst, CACHE_BLOCK_SIZE, (off_t)req->block_id * CACHE_BLOCK_SIZE) < 0) ? 1 : 0;
}

// registers req
int cache_register_req(struct cache *c, struct cache_req *req)
{
    if (c->n_pending >= PENDING_MAX)
    {
        printf("pending exceeded its limit\n");
        return 1;
    }
    c->pending[c->n_pending] = req;
    c->n_pending++;

    return 0;
};

int cache_fake_tick(struct cache *c)
{
    for (int i = 0; i < c->n_pending; i++)
    {
        struct cache_req *req = c->pending[i];
        if (cache_fetch(c, req) != 0)
            fprintf(stderr, "fetch failed: block %d\n", req->block_id);
        req->done(req);
    }
    c->n_pending = 0;

    // todo: registering a new request from inside done() is not supported

    return 0;
}