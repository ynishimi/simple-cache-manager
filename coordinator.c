#include <string.h>

#include "coordinator.h"

int coordinator_init(struct coordinator *co, int n_nodes, int n_blocks)
{
    memset(co, 0, sizeof(*co));
    if (n_nodes <= 0 || n_nodes > NODE_MAX || n_blocks <= 0 || n_blocks > BLOCK_MAX)
        return -1;

    co->n_nodes = n_nodes;
    co->n_blocks = n_blocks;
    return 0;
}

void coordinator_assign(struct coordinator *co, int node, int block_id)
{
    co->needs[node][block_id] = 1;
}

void coordinator_unassign(struct coordinator *co, int node, int block_id)
{
    co->needs[node][block_id] = 0;
}

void coordinator_mark_loaded(struct coordinator *co, int node, int block_id)
{
    co->has[node][block_id] = 1;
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

int coordinator_grant_evict(struct coordinator *co, int node, int block_id)
{
    int n_holders = 0;
    int waiting = 0;
    for (int i = 0; i < co->n_nodes; i++)
    {
        if (co->has[i][block_id])
            n_holders++;
        // a node that needs the block but does not have it yet
        if (co->needs[i][block_id] && !co->has[i][block_id])
            waiting = 1;
    }

    // the node is the last holder and someone is still waiting for the block
    if (n_holders == 1 && co->has[node][block_id] && waiting)
        return 0;

    // removes it here so that two holders cannot both be granted for the last copy
    co->has[node][block_id] = 0;
    return 1;
}
