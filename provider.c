#include <assert.h>
#include <stdio.h>
#include <errno.h>
#include <string.h>

#include "block.h"
#include "provider.h"
#include "cache.h"

#define PORT 8081

int provider_init(struct provider *p, struct cache *c)
{
    memset(p, 0, sizeof(*p));
    p->c = c;

    return 0;
}

void provider_destroy(struct provider *p)
{
}

struct provider_conn *provider_add_conn(struct provider *p)
{
    if (p->n_conns == CONN_MAX)
    {
        printf("conns exceeded its limit\n");
        return NULL;
    }

    struct provider_conn *conn = &p->conns[p->n_conns++];
    conn->p = p;
    return conn;
}

// registers req
int provider_register_req(struct provider *p, struct provider_req *req)
{
    if (req->off > SLOT_SIZE || req->len > SLOT_SIZE - req->off)
    {
        printf("req range exceeds the block\n");
        return 1;
    }

    if (req->conn < 0 || req->conn >= p->n_conns)
    {
        printf("req conn does not exist\n");
        return 1;
    }

    for (int i = 0; i < PENDING_MAX; i++)
    {
        if (p->pending[i] == NULL)
        {
            p->pending[i] = req;
            p->n_pending++;
            return 0;
        }
    }
    printf("pending exceeded its limit\n");
    return 1;
}

static void reserve_slot(struct provider *p, struct provider_req *req)
{
    if (req->slot == -1)
        req->slot = cache_reserve_slot(p->c, req->block_id);
}

static void send_req_msg(struct provider_conn *conn, struct provider_req *req)
{
    tcp_axwrite_all(&conn->w, &req->block_id, sizeof(req->block_id));
    req->state = REQ_LOADING;
}

// 4. if slots are given, starts loading from remote
static void reserve_slot_and_send_msg_req(struct provider *p)
{
    for (int i = 0; i < PENDING_MAX; i++)
    {
        struct provider_req *req = p->pending[i];
        if (req == NULL || req->state != REQ_WAIT_SLOT)
            continue;

        // one message at a time on each connection
        struct provider_conn *conn = &p->conns[req->conn];
        if (!conn->connected || !tcp_axwrite_available(&conn->w))
            continue;

        reserve_slot(p, req);
        if (req->slot == -1)
        {
            // slot not ready yet
            continue;
        }

        send_req_msg(conn, req);
    }
}

static int has_pending_on(struct provider *p, struct provider_conn *conn)
{
    for (int i = 0; i < PENDING_MAX; i++)
    {
        struct provider_req *req = p->pending[i];
        if (req != NULL && &p->conns[req->conn] == conn)
            return 1;
    }
    return 0;
}

// waits for the next block_msg on each connection; it arrives in on_read
static void start_recv_block_msg(struct provider *p)
{
    for (int i = 0; i < p->n_conns; i++)
    {
        struct provider_conn *conn = &p->conns[i];
        if (conn->connected && !conn->reading && has_pending_on(p, conn))
        {
            conn->reading = 1;
            tcp_axread_exact(&conn->r, &conn->msg, sizeof(conn->msg));
        }
    }
}

static void progress(struct provider *p)
{
    reserve_slot_and_send_msg_req(p);
    start_recv_block_msg(p);
}

void on_connect(void *ptr, int status)
{
    struct provider_conn *conn = ptr;
    if (status != 0)
    {
        printf("Connection Failed\n");
        return;
    }
    conn->connected = 1;
    tcp_reset_axwrite(&conn->w, &conn->sk);
    tcp_reset_axread(&conn->r, &conn->sk);
    progress(conn->p);
}

void on_write(void *ptr, ssize_t status)
{
    struct provider_conn *conn = ptr;
    int err = tcp_on_axwrite(&conn->w, status);
    if (err == EAGAIN)
        return;
    if (err != 0)
    {
        fprintf(stderr, "write: %s\n", strerror(err));
        return;
    }
    progress(conn->p);
}

// starts the registered requests: hits complete here, misses are loaded from remote
void provider_start(struct provider *p)
{
    for (int i = 0; i < PENDING_MAX; i++)
    {
        struct provider_req *req = p->pending[i];
        if (req == NULL)
            continue;

        // 1. if requests from reader exist, asks if cache holds them

        if (req->state == REQ_NEW)
        {
            // should we make this also nonblock?
            int slot_id = cache_locate(p->c, req->block_id);
            {
                if (slot_id == -1)
                {
                    // 2. if cache miss happens, mark as wait
                    req->state = REQ_WAIT_SLOT;
                }
                else
                {
                    // 3. if cache hits, resolves cache and mark requests as done
                    memcpy(req->dst, p->c->slots[slot_id].data + req->off, req->len);
                    req->state = REQ_DONE;
                }
            }
        }

        if (req->state == REQ_DONE || req->state == REQ_ERROR)
        {
            p->pending[i] = NULL;
            p->n_pending--;
        }
    }

    progress(p);
}

void provider_unlock_slot(struct provider *p, int slot_id)
{
    cache_unlock_slot(p->c, slot_id);
    // the slot may be evictable now, so retries requests waiting for a slot
    progress(p);
}

static void complete_req(struct provider_conn *conn)
{
    struct provider *p = conn->p;
    for (int i = 0; i < PENDING_MAX; i++)
    {
        struct provider_req *req = p->pending[i];
        if (req == NULL || req->state != REQ_LOADING || &p->conns[req->conn] != conn ||
            req->block_id != conn->msg.block_id)
            continue;

        if (!conn->msg.found)
        {
            // the peer does not have the block anymore
            cache_release_slot(p->c, req->slot);
            req->state = REQ_ERROR;
            p->pending[i] = NULL;
            p->n_pending--;
            break;
        }

        // load
        struct cache_slot *slot = &(p->c->slots[req->slot]);
        memcpy(slot->data, conn->msg.data, sizeof(slot->data));
        cache_mark_loaded(p->c, req->slot);
        memcpy(req->dst, slot->data + req->off, req->len);

        req->state = REQ_DONE;
        p->pending[i] = NULL;
        p->n_pending--;
        break;
    }
}

void on_read(void *ptr, ssize_t status)
{
    struct provider_conn *conn = ptr;
    ssize_t r = tcp_on_axread(&conn->r, status);
    if (r == -EAGAIN)
        return;
    conn->reading = 0;
    if (r <= 0)
    {
        fprintf(stderr, "read: %s\n", r == 0 ? "connection closed" : strerror((int)-r));
        return;
    }

    complete_req(conn);

    progress(conn->p);
}

// serving blocks to other nodes; they load them with their own provider

struct provider_serve *provider_add_serve(struct provider *p)
{
    if (p->n_serves == CONN_MAX)
    {
        printf("serves exceeded its limit\n");
        return NULL;
    }

    struct provider_serve *s = &p->serves[p->n_serves++];
    s->p = p;
    return s;
}

// waits for the next block_id; it arrives in serve_on_read
static void start_recv_block_id(struct provider_serve *s)
{
    tcp_axread_exact(&s->r, &s->block_id, sizeof(s->block_id));
}

void provider_start_serve(struct provider_serve *s)
{
    tcp_reset_axwrite(&s->w, &s->sk);
    tcp_reset_axread(&s->r, &s->sk);
    start_recv_block_id(s);
}

void serve_on_read(void *ptr, ssize_t status)
{
    struct provider_serve *s = ptr;
    ssize_t r = tcp_on_axread(&s->r, status);
    if (r == -EAGAIN)
        return;
    if (r <= 0)
    {
        fprintf(stderr, "serve read: %s\n", r == 0 ? "connection closed" : strerror((int)-r));
        return;
    }

    // the block is copied into msg, so the slot can be evicted while sending
    s->msg.block_id = s->block_id;
    s->msg.found = cache_read_block(s->p->c, s->block_id, s->msg.data) == 0;
    tcp_axwrite_all(&s->w, &s->msg, sizeof(s->msg));
}

void serve_on_write(void *ptr, ssize_t status)
{
    struct provider_serve *s = ptr;
    int err = tcp_on_axwrite(&s->w, status);
    if (err == EAGAIN)
        return;
    if (err != 0)
    {
        fprintf(stderr, "serve write: %s\n", strerror(err));
        return;
    }

    start_recv_block_id(s);
}
