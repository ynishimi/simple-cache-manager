# usage

```sh
cc -g -O0 -Wall -fsanitize=address,undefined server.c -o server.out && ./server.out
```

```sh
cc -g -O0 -Wall -fsanitize=address,undefined main.c provider.c cache.c -o cache_test.out && ./cache_test.out
```
