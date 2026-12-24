#include <assert.h>
#include <stdio.h>

#include "cache.h"
#include "coordinator.h"
#include "node_ctrl.h"

// follows the sequence diagram on the board with two nodes, 0 and 1

static void load(struct cache *c, int block_id)
{
    int slot_id = cache_reserve_slot(c, block_id);
    cache_mark_loaded(c, slot_id);
}

static int is_locked(struct cache *c, int block_id)
{
    for (int i = 0; i < c->n_slots; i++)
    {
        if (c->slots[i].state == SLOT_VALID && c->slots[i].block_id == block_id)
            return c->slots[i].n_locks > 0;
    }
    return 0;
}

// sends a node all of its orders
static void send_orders(struct coordinator *co, int node, struct node_ctrl *nc)
{
    struct ctrl_msg orders[BLOCK_MAX];
    int n = coordinator_orders(co, node, orders);
    for (int i = 0; i < n; i++)
        node_ctrl_apply(nc, &orders[i]);
}

int main(void)
{
    struct cache c0, c1;
    cache_init(&c0, 2);
    cache_init(&c1, 2);
    struct node_ctrl n0, n1;
    node_ctrl_init(&n0, &c0);
    node_ctrl_init(&n1, &c1);

    // node 0 has block 1, node 1 waits for it
    load(&c0, 1);

    // 1. init: the coordinator asks every node
    struct node_report reports[2];
    node_ctrl_report(&n0, &reports[0]);
    node_ctrl_report(&n1, &reports[1]);
    reports[1].needs[1] = 1;

    struct coordinator co;
    coordinator_start(&co, 2, 4, reports);
    assert(co.gen == 1);
    assert(coordinator_find_holder(&co, 1) == 0);

    // 2. lock: node 1 waits for block 1, so node 0 locks it
    send_orders(&co, 0, &n0);
    assert(is_locked(&c0, 1));

    // 3. unlock: not while node 1 is still waiting
    assert(coordinator_allow_unlock(&co, 0, 1) == 0);

    // node 1 loads block 1 from node 0, then node 0 may unlock it
    load(&c1, 1);
    coordinator_mark_loaded(&co, 1, 1);
    assert(coordinator_allow_unlock(&co, 0, 1) == 1);
    struct ctrl_msg unlock = {.type = CTRL_UNLOCK, .gen = co.gen, .block_id = 1};
    node_ctrl_apply(&n0, &unlock);
    assert(!is_locked(&c0, 1));

    // node 0 locks block 1 again for a while, as if node 1 waits for it once more
    struct ctrl_msg lock = {.type = CTRL_LOCK, .gen = co.gen, .block_id = 1};
    node_ctrl_apply(&n0, &lock);

    // 4. restart: the coordinator dies while nobody waits; a new one asks again
    node_ctrl_report(&n0, &reports[0]);
    node_ctrl_report(&n1, &reports[1]);
    assert(reports[0].locked[1]);

    struct coordinator co2;
    coordinator_start(&co2, 2, 4, reports);
    assert(co2.gen == 2);

    // only the lock nobody needs is undone
    send_orders(&co2, 0, &n0);
    assert(!is_locked(&c0, 1));

    // 5. an order from the old coordinator arrives late and is ignored
    assert(node_ctrl_apply(&n0, &lock) == -1);
    assert(!is_locked(&c0, 1));

    cache_destroy(&c0);
    cache_destroy(&c1);
    printf("coordinator test passed\n");
    return 0;
}
