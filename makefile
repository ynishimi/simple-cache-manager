CFLAGS = -g -O0 -Wall -fsanitize=address,undefined

cache_test.out: main.c provider.c cache.c block.h cache.h provider.h
	cc $(CFLAGS) main.c provider.c cache.c -o cache_test.out

clean:
	rm -rf *.out