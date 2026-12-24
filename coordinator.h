#pragma once

#define NODE_MAX 8
#define BLOCK_MAX 64

// The coordinator does the following:
// - holds a table of which node's cache has which block
// - holds the assignment of which node needs which block
// - tells a node where to fetch a block from
// - grants eviction only if no node still needs the block from that node

struct coordinator
{
    int n_nodes;
    int n_blocks;
    // has[node][block] is 1 if the node's cache holds the block
    int has[NODE_MAX][BLOCK_MAX];
    // needs[node][block] is 1 if the block is assigned to the node
    int needs[NODE_MAX][BLOCK_MAX];
};

int coordinator_init(struct coordinator *co, int n_nodes, int n_blocks);

void coordinator_assign(struct coordinator *co, int node, int block_id);
void coordinator_unassign(struct coordinator *co, int node, int block_id);

// a node reports that it has loaded the block
void coordinator_mark_loaded(struct coordinator *co, int node, int block_id);

// returns a node holding the block, or -1 if only the server has it
int coordinator_find_holder(struct coordinator *co, int block_id);

// returns 1 and removes the block from the node in the table if eviction is granted.
// denied if the node is the last holder and another node still needs the block.
int coordinator_grant_evict(struct coordinator *co, int node, int block_id);
