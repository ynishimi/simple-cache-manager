#pragma once

#define NODE_MAX 8
#define BLOCK_MAX 64

// The coordinator does the following:
// - asks every node what it has, has locked and waits for, and builds a table
// - tells nodes to lock blocks that others wait for, and to unlock the rest
// - answers whether a node may unlock a block
// When it dies, a new one does the same with a newer generation.

// what a node tells the coordinator
struct node_report
{
    // largest generation the node has seen
    int gen;
    int has[BLOCK_MAX];
    int locked[BLOCK_MAX];
    // the node waits for the block
    int needs[BLOCK_MAX];
};

enum ctrl_type
{
    CTRL_LOCK,
    CTRL_UNLOCK,
};

// an order from the coordinator to a node
struct ctrl_msg
{
    enum ctrl_type type;
    int gen;
    int block_id;
};

struct coordinator
{
    int gen;
    int n_nodes;
    int n_blocks;
    int has[NODE_MAX][BLOCK_MAX];
    int locked[NODE_MAX][BLOCK_MAX];
    int needs[NODE_MAX][BLOCK_MAX];
};

// builds the table from the reports and takes a generation newer than any node has seen
int coordinator_start(struct coordinator *co, int n_nodes, int n_blocks, const struct node_report *reports);

// writes the orders for a node into out and returns how many there are
int coordinator_orders(struct coordinator *co, int node, struct ctrl_msg *out);

// a node asks to unlock a block; returns 1 if it may
int coordinator_allow_unlock(struct coordinator *co, int node, int block_id);

// a node reports that it has loaded a block
void coordinator_mark_loaded(struct coordinator *co, int node, int block_id);

// returns a node that has the block, or -1 if only the client has it
int coordinator_find_holder(struct coordinator *co, int block_id);
