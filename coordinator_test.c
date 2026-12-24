#include <assert.h>
#include <stdio.h>

#include "coordinator.h"

int main(void)
{
    struct coordinator co;
    coordinator_init(&co, 2, 4);

    // node 0 holds block 1 and node 1 holds block 2
    coordinator_assign(&co, 0, 1);
    coordinator_mark_loaded(&co, 0, 1);
    coordinator_assign(&co, 1, 2);
    coordinator_mark_loaded(&co, 1, 2);

    // the assignment changes: node 0 needs block 3 and node 1 needs block 1
    coordinator_unassign(&co, 0, 1);
    coordinator_assign(&co, 0, 3);
    coordinator_unassign(&co, 1, 2);
    coordinator_assign(&co, 1, 1);

    // block 3 is not on any node, so node 0 loads it from the server
    assert(coordinator_find_holder(&co, 3) == -1);

    // node 1 fetches block 1 from node 0, so node 0 cannot evict it yet
    assert(coordinator_find_holder(&co, 1) == 0);
    assert(coordinator_grant_evict(&co, 0, 1) == 0);

    // nobody needs block 2 anymore
    assert(coordinator_grant_evict(&co, 1, 2) == 1);

    // once node 1 has block 1, node 0 can evict it
    coordinator_mark_loaded(&co, 1, 1);
    assert(coordinator_grant_evict(&co, 0, 1) == 1);
    assert(coordinator_find_holder(&co, 1) == 1);

    printf("coordinator test passed\n");
    return 0;
}
