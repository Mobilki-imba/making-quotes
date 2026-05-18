KDIR := /lib/modules/$(shell uname -r)/build
PWD  := $(shell pwd)

obj-m += quotes.o

CC ?= gcc
CFLAGS := -O2 -Wall -Wextra -I.

.PHONY: all clean install uninstall reload userspace test

all:
	$(MAKE) -C $(KDIR) M=$(PWD) modules

clean:
	$(MAKE) -C $(KDIR) M=$(PWD) clean
	rm -f test_cli userspace/quotes_daemon userspace/*.o

install: all
	sudo insmod quotes.ko || true
	sudo chmod 660 /dev/quotes

uninstall:
	sudo rmmod quotes || true

reload: uninstall install

test:
	$(CC) $(CFLAGS) -o test_cli test_cli.c

userspace:
	$(CC) $(CFLAGS) -o userspace/quotes_daemon userspace/quotes_daemon.c