#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "peer.h"

int peer_init(struct peer *pe, struct cache *c)
{
    memset(pe, 0, sizeof(*pe));
    pe->c = c;

    return 0;
}

// waits for the next block_id; it arrives in peer_on_read
static void start_recv_block_id(struct peer *pe)
{
    tcp_axread_exact(&pe->r, &pe->block_id, sizeof(pe->block_id));
}

void peer_start(struct peer *pe)
{
    tcp_reset_axwrite(&pe->w, &pe->sk);
    tcp_reset_axread(&pe->r, &pe->sk);
    start_recv_block_id(pe);
}

void peer_on_read(void *ptr, ssize_t status)
{
    struct peer *pe = ptr;
    ssize_t r = tcp_on_axread(&pe->r, status);
    if (r == -EAGAIN)
        return;
    if (r <= 0)
    {
        fprintf(stderr, "peer read: %s\n", r == 0 ? "connection closed" : strerror((int)-r));
        return;
    }

    // the block is copied into msg, so the slot can be evicted while sending
    pe->msg.block_id = pe->block_id;
    pe->msg.found = cache_read_block(pe->c, pe->block_id, pe->msg.data) == 0;
    tcp_axwrite_all(&pe->w, &pe->msg, sizeof(pe->msg));
}

void peer_on_write(void *ptr, ssize_t status)
{
    struct peer *pe = ptr;
    int err = tcp_on_axwrite(&pe->w, status);
    if (err == EAGAIN)
        return;
    if (err != 0)
    {
        fprintf(stderr, "peer write: %s\n", strerror(err));
        return;
    }

    start_recv_block_id(pe);
}
