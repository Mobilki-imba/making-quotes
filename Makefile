KDIR := /lib/modules/$(shell uname -r)/build
OUT  := output

obj-m += quotes.o

CFLAGS := -O2 -Wall -Wextra -I.

.PHONY: all clean install uninstall reload userspace test

all:
	@mkdir -p $(OUT)
	$(MAKE) -C $(KDIR) M=$(CURDIR) MO=$(CURDIR)/$(OUT) modules

clean:
	$(MAKE) -C $(KDIR) M=$(CURDIR) MO=$(CURDIR)/$(OUT) clean
	rm -f $(OUT)/test_cli $(OUT)/quotes_daemon

install: all
	sudo insmod $(OUT)/quotes.ko || true
	sudo chmod 660 /dev/quotes

uninstall:
	sudo rmmod quotes || true

reload: uninstall install

test:
	@mkdir -p $(OUT)/test
	$(CC) $(CFLAGS) -o $(OUT)/test/test_cli test/test_cli.c

userspace:
	@mkdir -p $(OUT)
	$(CC) $(CFLAGS) -o $(OUT)/quotes_daemon userspace/quotes_daemon.c
