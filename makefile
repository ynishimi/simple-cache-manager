CFLAGS = -g -O0 -Wall -fsanitize=address,undefined -I../dst-master/include

AX = ../dst-master/ax/loop.c ../dst-master/ax/tcp.c ../dst-master/ax/read.c \
     ../dst-master/ax/write.c ../dst-master/ax/time.c ../dst-master/net/socket.c

cache_test.out: main.c provider.c cache.c block.h cache.h provider.h
	cc $(CFLAGS) main.c provider.c cache.c $(AX) -o cache_test.out

server.out: server.c block.h
	cc $(CFLAGS) server.c -o server.out

clean:
	rm -rf *.out *.dSYM
