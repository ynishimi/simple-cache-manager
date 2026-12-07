#include <assert.h>
#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <arpa/inet.h>
#include <string.h>
#include <sys/socket.h>

#include "cacheManager.h"

#define PORT 8080

int cache_init(struct cache *c)
{
    // connect to server
    struct sockaddr_in serv_addr;
    if ((c->fd = socket(AF_INET, SOCK_STREAM, 0)) < 0)
    {
        printf("\n Socket creation error \n");
        return -1;
    }

    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(PORT);

    // Convert IPv4 and IPv6 addresses from text to binary
    // form
    if (inet_pton(AF_INET, "127.0.0.1", &serv_addr.sin_addr) <= 0)
    {
        printf(
            "\nInvalid address/ Address not supported \n");
        return -1;
    }

    if ((connect(c->fd, (struct sockaddr *)&serv_addr,
                 sizeof(serv_addr))) < 0)
    {
        printf("\nConnection Failed \n");
        return -1;
    }
    // make fd nonblocking
    fcntl(c->fd, F_SETFL, O_NONBLOCK);

    return 0;
};

// registers req
int cache_register_req(struct cache *c, struct cache_req *req)
{
    for (int i = 0; i < PENDING_MAX; i++)
    {
        if (c->pending[i] == NULL)
        {
            c->pending[i] = req;
            c->n_pending++;
            return 0;
        }
    }
    printf("pending exceeded its limit\n");
    return 1;
}

void cache_poll(struct cache *c)
{
    // send
    for (int i = 0; i < PENDING_MAX; i++)
    {
        struct cache_req *req = c->pending[i];
        if (req != NULL && !req->sent)
        {
            send(c->fd, &req->block_id, sizeof(req->block_id), 0);
            req->sent = 1;
        }
    }

    // recv
    struct block_msg msg;
    ssize_t r = read(c->fd, &msg, sizeof(msg));
    if (r < 0 && errno == EWOULDBLOCK)
        return;
    if (r < 0)
    {
        perror("read");
        return;
    }

    struct cache_req *req = NULL;
    int idx = -1;
    for (int i = 0; i < PENDING_MAX; i++)
    {
        // locate corresponding request
        if (c->pending[i] != NULL && c->pending[i]->sent && c->pending[i]->block_id == msg.block_id)
        {
            req = c->pending[i];
            idx = i;
            break;
        }
    }
    if (req == NULL)
    {
        fprintf(stderr, "unknown block %d\n", msg.block_id);
        return;
    }

    memcpy(req->dst, msg.data, CACHE_BLOCK_SIZE);

    req->done(req);
    c->pending[idx] = NULL;
    c->n_pending--;
    assert(c->n_pending >= 0);
}