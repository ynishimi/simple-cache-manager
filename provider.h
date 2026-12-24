#pragma once

#include <stddef.h>

#include "ax/read.h"
#include "ax/tcp.h"
#include "ax/write.h"

#include "cache.h"

#define PENDING_MAX 8

enum req_state
{
    REQ_NEW,
    REQ_WAIT_SLOT,
    REQ_LOADING,
    REQ_DONE,
    REQ_ERROR,
};

// request by a reader
struct provider_req
{
    int block_id;
    size_t off;
    size_t len;
    unsigned char *dst;
    enum req_state state;
    int slot;
    // index of the connection to load from; 0 is the first one added (e.g. the server)
    int conn;
};

#define CONN_MAX 4

struct provider;

// a connection to one source of blocks: the server or another node
struct provider_conn
{
    struct provider *p;
    tcp_axsock_t sk;
    struct tcp_axwrite_t w;
    struct tcp_axread_t r;
    int connected;
    int reading;
    struct block_msg msg;
};

// a connection from another node that loads blocks from this node's cache
struct provider_serve
{
    struct provider *p;
    tcp_axsock_t sk;
    struct tcp_axwrite_t w;
    struct tcp_axread_t r;
    // requested block
    int block_id;
    struct block_msg msg;
};

struct provider
{
    struct provider_conn conns[CONN_MAX];
    int n_conns;
    struct provider_serve serves[CONN_MAX];
    int n_serves;
    struct cache *c;
    // todo: array is not good as we don't want to care about which place in array to put new req. should we use intrusive a linked list?
    struct provider_req *pending[PENDING_MAX];
    int n_pending;
};

int provider_init(struct provider *p, struct cache *c);
void provider_destroy(struct provider *p);

// adds a connection; set it up with tcp_init_axsock (ptr is the returned conn) and connect it
struct provider_conn *provider_add_conn(struct provider *p);

// adds a connection from another node; set it up with serve_on_read / serve_on_write as callbacks
// (ptr is the returned serve), then call provider_start_serve once it is connected (e.g. accepted)
struct provider_serve *provider_add_serve(struct provider *p);
void provider_start_serve(struct provider_serve *s);

int provider_register_req(struct provider *p, struct provider_req *req);

void provider_start(struct provider *p);

// unlocks the slot and retries requests waiting for a slot
void provider_unlock_slot(struct provider *p, int slot_id);

// callbacks for tcp_axsock_ops (ptr is struct provider_conn *)
void on_connect(void *ptr, int status);
void on_write(void *ptr, ssize_t status);
void on_read(void *ptr, ssize_t status);

// callbacks for tcp_axsock_ops of a serving connection (ptr is struct provider_serve *)
void serve_on_read(void *ptr, ssize_t status);
void serve_on_write(void *ptr, ssize_t status);
