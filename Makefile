CFLAGS ?= -O2
WARN = -std=c11 -D_DEFAULT_SOURCE -Wall -Wextra -Wpedantic -Wshadow

meltdown: main.c reactor.c reactor.h
	$(CC) $(CFLAGS) $(WARN) -o $@ main.c reactor.c

test: tests/test.c reactor.c reactor.h
	$(CC) $(CFLAGS) $(WARN) -o tests/test tests/test.c reactor.c -lm
	./tests/test

install: meltdown
	install -Dm755 meltdown $(DESTDIR)$(or $(PREFIX),/usr/local)/bin/meltdown

clean:
	rm -f meltdown tests/test

.PHONY: test install clean
