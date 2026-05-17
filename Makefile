KDIR := /lib/modules/$(shell uname -r)/build
OUT  := output

.PHONY: all clean

obj-m += stockfeed.o
all:
	$(MAKE) -C $(KDIR) M=$(CURDIR) MO=$(CURDIR)/$(OUT) modules

clean:
	$(MAKE) -C $(KDIR) M=$(CURDIR) MO=$(CURDIR)/$(OUT) clean