#include <string.h>

#include "node_ctrl.h"

void node_ctrl_init(struct node_ctrl *nc, struct cache *c)
{
    memset(nc, 0, sizeof(*nc));
    nc->c = c;
}

void node_ctrl_report(struct node_ctrl *nc, struct node_report *r)
{
    memset(r, 0, sizeof(*r));
    r->gen = nc->gen;
    for (int i = 0; i < nc->c->n_slots; i++)
    {
        struct cache_slot *slot = &nc->c->slots[i];
        if (slot->state != SLOT_VALID)
            continue;
        r->has[slot->block_id] = 1;
        r->locked[slot->block_id] = slot->n_locks > 0;
    }
}

static void unlock_block(struct cache *c, int block_id)
{
    for (int i = 0; i < c->n_slots; i++)
    {
        if (c->slots[i].state == SLOT_VALID && c->slots[i].block_id == block_id && c->slots[i].n_locks > 0)
        {
            cache_unlock_slot(c, i);
            return;
        }
    }
}

int node_ctrl_apply(struct node_ctrl *nc, const struct ctrl_msg *m)
{
    if (m->gen < nc->gen)
        return -1;
    nc->gen = m->gen;

    if (m->type == CTRL_LOCK)
        cache_lock_slot(nc->c, m->block_id);
    else
        unlock_block(nc->c, m->block_id);
    return 0;
}
