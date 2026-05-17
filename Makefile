KDIR := /lib/modules/$(shell uname -r)/build
OUT  := output

.PHONY: all clean test

obj-m += stockfeed.o
all:
	$(MAKE) -C $(KDIR) M=$(CURDIR) MO=$(CURDIR)/$(OUT) modules

clean:
	$(MAKE) -C $(KDIR) M=$(CURDIR) MO=$(CURDIR)/$(OUT) clean
	$(MAKE) -C test clean

test: all
	$(MAKE) -C test run