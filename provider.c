#include <assert.h>
#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <arpa/inet.h>
#include <string.h>
#include <sys/socket.h>

#include "block.h"
#include "provider.h"
#include "cache.h"

#define PORT 8080

int provider_fake_init(struct provider *p, struct cache *c, const char *path)
{
    memset(p, 0, sizeof(*p));
    p->fd = -1;

    p->fd = open(path, O_RDONLY);
    if (p->fd < 0)
        return -1;

    p->c = c;

    return 0;
}

// int provider_init(struct provider *p, struct cache *c)
// {
//     memset(p, 0, sizeof(*p));
//     p->fd = -1;

//     // connect to server
//     struct sockaddr_in serv_addr;
//     if ((p->fd = socket(AF_INET, SOCK_STREAM, 0)) < 0)
//     {
//         printf("\n Socket creation error \n");
//         return -1;
//     }

//     serv_addr.sin_family = AF_INET;
//     serv_addr.sin_port = htons(PORT);

//     // Convert IPv4 and IPv6 addresses from text to binary
//     // form
//     if (inet_pton(AF_INET, "127.0.0.1", &serv_addr.sin_addr) <= 0)
//     {
//         printf(
//             "\nInvalid address/ Address not supported \n");
//         provider_destroy(p);
//         return -1;
//     }

//     if ((connect(p->fd, (struct sockaddr *)&serv_addr,
//                  sizeof(serv_addr))) < 0)
//     {
//         printf("\nConnection Failed \n");
//         provider_destroy(p);
//         return -1;
//     }
//     // make fd nonblocking
//     fcntl(p->fd, F_SETFL, O_NONBLOCK);

//     return 0;
// }

void provider_destroy(struct provider *p)
{
    if (p->fd >= 0)
    {
        close(p->fd);
        p->fd = -1;
    }
}

// registers req
int provider_register_req(struct provider *p, struct provider_req *req)
{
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

void provider_poll(struct provider *p)
{
    for (int i = 0; i < PENDING_MAX; i++)
    {
        struct provider_req *req = p->pending[i];
        if (req == NULL)
            continue;

        // 1. if requests from reader exist, asks if cache holds them

        // todo: why not this funciton cache's member function?
        if (req->state == REQ_NEW)
        {
            // should we make this also nonblock?
            int slot_id = cache_load_req(p->c, req->block_id);
            {
                if (slot_id == -1)
                {
                    // 2. if cache miss happens, requests a new slot
                    req->state = REQ_WAIT_SLOT;
                }
                else
                {
                    // 3. if cache hits, resolves cache and mark requests as done
                    // get data
                    // todo: do we have to make it nonblock?
                    memcpy(req->dst, p->c->slots[slot_id].data, SLOT_SIZE);

                    req->state = REQ_DONE;
                }
            }
        }

        // 4. if slots are given, starts loading from remote
        // todo: local load for now
        if (req->state == REQ_WAIT_SLOT)
        {
            if (req->slot == -1)
            {
                req->slot = cache_reserve_slot(p->c, req->block_id);
                if (req->slot == -1)
                {
                    // slot not ready yet
                    continue;
                }
            }

            // load
            struct cache_slot *slot = &(p->c->slots[req->slot]);
            ssize_t r = pread(p->fd, slot->data, sizeof(slot->data), (off_t)req->block_id * SLOT_SIZE);
            if (r < 0 && errno == EWOULDBLOCK)
                continue;
            if (r < 0)
            {
                perror("read");
                cache_release_slot(p->c, req->slot);
                req->state = REQ_ERROR;
            }
            else
            {
                cache_mark_loaded(p->c, req->slot);
                memcpy(req->dst, slot->data, SLOT_SIZE);

                req->state = REQ_DONE;
            }
        }

        if (req->state == REQ_DONE || req->state == REQ_ERROR)
        {
            p->pending[i] = NULL;
            p->n_pending--;
        }
    }

    // for (int i = 0; i < PENDING_MAX; i++)
    // {
    //     struct provider_req *req = p->pending[i];
    //     if (req != NULL && !req->sent)
    //     {
    //         // send(p->fd, &req->block_id, sizeof(req->block_id), 0);
    //         req->sent = 1;
    //     }
    // }

    // // parse and recv msg
    // // todo: save this msg directly to cache slot(s)
    // struct block_msg msg;
    // // ssize_t r = read(p->fd, &msg, sizeof(msg));

    // // fake read from local file in a blocking manner
    // ssize_t r = 0;
    // msg.block_id = -1;
    // for (int i = 0; i < PENDING_MAX; i++)
    // {
    //     if (p->pending[i] != NULL && p->pending[i]->sent)
    //     {
    //         msg.block_id = p->pending[i]->block_id;
    //         r = pread(p->fd, msg.data, SLOT_SIZE, (off_t)msg.block_id * SLOT_SIZE);
    //         break;
    //     }
    // }
    // if (r < 0 && errno == EWOULDBLOCK)
    //     return;
    // if (r < 0)
    // {
    //     perror("read");
    //     return;
    // }

    // // send cache back to reader
    // // todo: this part should be decoupled from the waiting of the data above, since cache might hit
    // struct provider_req *req = NULL;
    // int idx = -1;
    // for (int i = 0; i < PENDING_MAX; i++)
    // {
    //     // locate corresponding request
    //     if (p->pending[i] != NULL && p->pending[i]->sent && p->pending[i]->block_id == msg.block_id)
    //     {
    //         req = p->pending[i];
    //         idx = i;
    //         break;
    //     }
    // }
    // if (req == NULL)
    // {
    //     fprintf(stderr, "unknown block %d\n", msg.block_id);
    //     return;
    // }

    // memcpy(req->dst, msg.data, SLOT_SIZE);

    // req->done(req);
    // p->pending[idx] = NULL;
    // p->n_pending--;
    // assert(p->n_pending >= 0);
}