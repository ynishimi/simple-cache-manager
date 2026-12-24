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

A node serves blocks in its cache to other nodes with `struct peer` (peer.c).
The other node fetches them with its provider, as it does from server.c.
Wiring: accept a connection into `pe.sk` with `peer_on_read` / `peer_on_write`
as callbacks, then call `peer_start(&pe)`.
