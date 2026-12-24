#include <string.h>

#include "coordinator.h"

int coordinator_start(struct coordinator *co, int n_nodes, int n_blocks, const struct node_report *reports)
{
    memset(co, 0, sizeof(*co));
    if (n_nodes <= 0 || n_nodes > NODE_MAX || n_blocks <= 0 || n_blocks > BLOCK_MAX)
        return -1;

    co->n_nodes = n_nodes;
    co->n_blocks = n_blocks;
    for (int node = 0; node < n_nodes; node++)
    {
        const struct node_report *r = &reports[node];
        if (r->gen > co->gen)
            co->gen = r->gen;
        for (int b = 0; b < n_blocks; b++)
        {
            co->has[node][b] = r->has[b];
            co->locked[node][b] = r->locked[b];
            co->needs[node][b] = r->needs[b];
        }
    }

    // newer than any coordinator before
    co->gen++;
    return 0;
}

// another node waits for the block
static int someone_else_needs(struct coordinator *co, int node, int block_id)
{
    for (int i = 0; i < co->n_nodes; i++)
    {
        if (i != node && co->needs[i][block_id])
            return 1;
    }
    return 0;
}

int coordinator_orders(struct coordinator *co, int node, struct ctrl_msg *out)
{
    int n = 0;
    for (int b = 0; b < co->n_blocks; b++)
    {
        if (!co->has[node][b])
            continue;

        int should_lock = someone_else_needs(co, node, b);
        if (should_lock && !co->locked[node][b])
        {
            out[n++] = (struct ctrl_msg){.type = CTRL_LOCK, .gen = co->gen, .block_id = b};
            co->locked[node][b] = 1;
        }
        else if (!should_lock && co->locked[node][b])
        {
            out[n++] = (struct ctrl_msg){.type = CTRL_UNLOCK, .gen = co->gen, .block_id = b};
            co->locked[node][b] = 0;
        }
    }
    return n;
}

int coordinator_allow_unlock(struct coordinator *co, int node, int block_id)
{
    if (someone_else_needs(co, node, block_id))
        return 0;

    // the node will evict it
    co->locked[node][block_id] = 0;
    co->has[node][block_id] = 0;
    return 1;
}

void coordinator_mark_loaded(struct coordinator *co, int node, int block_id)
{
    co->has[node][block_id] = 1;
    co->needs[node][block_id] = 0;
}

int coordinator_find_holder(struct coordinator *co, int block_id)
{
    for (int node = 0; node < co->n_nodes; node++)
    {
        if (co->has[node][block_id])
            return node;
    }
    return -1;
}
