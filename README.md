# stockfeed

Linux kernel module that exposes a synthetic stock price feed on a misc character device (`/dev/stockfeed`). Each `read()` advances a Monte Carlo–style price model and returns a JSON quote.

Example output:

```json
{"symbol":"AAPL","price":123.456789,"action_ts":1715961600}
```

## Prerequisites

- Linux with kernel headers matching your running kernel
- Build tools: `gcc`, `make`
- Root access to load/unload kernel modules

## Build

From the project root:

```bash
make
```

The compiled module is written to `output/stockfeed.ko`.

Clean build artifacts:

```bash
make clean
```

## Deploy (load module)

Load the module (requires root):

```bash
sudo insmod output/stockfeed.ko
```

Confirm it is loaded and the device exists:

```bash
lsmod | grep stockfeed
ls -l /dev/stockfeed
```

View kernel messages:

```bash
dmesg | tail
```

You should see `stockfeed: registered /dev/stockfeed`.

### Manual smoke test

Read a quote (each read generates a new tick):

```bash
sudo cat /dev/stockfeed
```

Read several quotes in a loop:

```bash
while true; do sudo dd if=/dev/stockfeed bs=256 count=1 2>/dev/null; sleep 1; done
```

## Unload

```bash
sudo rmmod stockfeed
```

## Automated tests

Userspace tests in `test/` (C) exercise load/unload, device reads, JSON format, and that successive reads differ.

Build the test binary:

```bash
make -C test
```

Run the full suite (builds module and tests, requires root):

```bash
make test
```

Or manually:

```bash
make
make -C test
sudo ./test/output/stockfeed_test
```

The test binary loads the module, runs all checks, and unloads it on exit.

## Project layout

```
making-quotes/
├── stockfeed.c      # kernel module source
├── Makefile         # build (Kbuild out-of-tree)
├── output/          # build artifacts (stockfeed.ko)
├── test/
│   ├── Makefile
│   ├── test_main.c
│   ├── test_common.c
│   ├── test_load.c
│   ├── test_read.c
│   ├── test_json.c
│   └── output/           # build artifacts (stockfeed_test, *.o)
└── README.md
```

## License

GPL-2.0 (see `stockfeed.c`).
