CC ?= gcc
CFLAGS ?= -O2 -Wall -Wextra -Werror
SOURCES = main.c functional.c hold.c stress.c

check: $(SOURCES) tests.h
	$(CC) $(CFLAGS) -pthread $(SOURCES) -o $@

.PHONY: clean
clean:
	$(RM) check
