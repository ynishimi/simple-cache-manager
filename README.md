# usage

```sh
make cache_test.out server.out
./server.out
./cache_test.out
```

## tests without the server

```sh
make cache_lock_test.out coordinator_test.out
./cache_lock_test.out
./coordinator_test.out
```

## peer transfer

A node loads blocks from other nodes and serves its own, both with its provider.
- loading: add a connection with `provider_add_conn` and set `req->conn` to it
- serving: accept a connection into `provider_add_serve(&p)->sk` with
  `serve_on_read` / `serve_on_write` as callbacks, then call `provider_start_serve`

## coordinator

The coordinator asks every node for a `node_report`, then sends `ctrl_msg` orders
(lock / unlock). A node asks `coordinator_allow_unlock` before evicting a locked block.
A new coordinator takes a generation newer than any node has seen; nodes ignore older orders.
The messages are passed by function calls for now (see coordinator_test.c), not over the network.
