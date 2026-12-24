#pragma once

#include <stddef.h>

#include "ax/read.h"
#include "ax/tcp.h"
#include "ax/write.h"

#include "block.h"
#include "cache.h"

// serves blocks in the cache to another node over one connection.
// the other node uses its provider, so the messages are the same as with server.c.
struct peer
{
    tcp_axsock_t sk;
    struct tcp_axwrite_t w;
    struct tcp_axread_t r;
    struct cache *c;
    // requested block
    int block_id;
    struct block_msg msg;
};

int peer_init(struct peer *pe, struct cache *c);

// starts serving; call once pe->sk is connected (e.g. accepted)
void peer_start(struct peer *pe);

// callbacks for tcp_axsock_ops (ptr is struct peer *)
void peer_on_read(void *ptr, ssize_t status);
void peer_on_write(void *ptr, ssize_t status);
