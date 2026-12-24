#pragma once

#include "cache.h"
#include "coordinator.h"

// a node's side of the control plane: answers the coordinator and follows its orders
struct node_ctrl
{
    struct cache *c;
    // largest generation seen so far
    int gen;
};

void node_ctrl_init(struct node_ctrl *nc, struct cache *c);

// writes what the cache has and has locked into r; the caller sets r->needs
void node_ctrl_report(struct node_ctrl *nc, struct node_report *r);

// follows an order; returns -1 and ignores it if it is from an older coordinator
int node_ctrl_apply(struct node_ctrl *nc, const struct ctrl_msg *m);
