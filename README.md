# quotes

Linux kernel module that emulates an exchange quote feed on `/dev/quotes`. Userspace clients configure instruments with `ioctl`, then read a stream of packed binary ticks (`struct quote_tick`, 52 bytes each).

Shared types and ioctl definitions live in `quotes.h` (used by both the kernel module and userspace tools).

## Protocol

Each `read()` blocks until a fresh tick is available, then returns one `quote_tick`:

| Field            | Type   | Description                          |
|------------------|--------|--------------------------------------|
| `instrument_id`  | u32    | Instrument index (0 … 31)            |
| `ticker`         | char[8]| ASCII ticker, e.g. `SBER`            |
| `timestamp_ns`   | s64    | `CLOCK_MONOTONIC`, nanoseconds       |
| `price_micro`    | s64    | Price × 1 000 000                    |
| `volume`         | u32    | Tick volume                          |
| `bid_micro`      | s64    | Best bid × 1 000 000                 |
| `ask_micro`      | s64    | Best ask × 1 000 000                 |
| `flags`          | u32    | Reserved (0)                         |

Prices use geometric Brownian motion per instrument. Each instrument has its own high-resolution timer and a 256-slot ring buffer; stale ticks (>500 ms) are dropped.

### ioctl commands

| Command                  | Direction | Purpose                                      |
|--------------------------|-----------|----------------------------------------------|
| `QUOTES_SET_INSTRUMENTS` | write     | Configure up to 32 instruments, start timers |
| `QUOTES_GET_STATS`       | read      | `total_ticks`, `ticks_dropped`, `uptime_sec` |
| `QUOTES_RESET`           | —         | Clear ring buffers and stats, restart timers |
| `QUOTES_SET_SEED`        | write     | Mix a u64 into the kernel RNG pool           |

`QUOTES_SET_INSTRUMENTS` must be called before ticks are produced — no instruments are active at load time.

## Prerequisites

- Linux with kernel headers matching your running kernel
- `gcc`, `make`
- Root access to load/unload kernel modules

On Debian/Ubuntu:

```bash
sudo apt install build-essential linux-headers-$(uname -r)
```

## Build

From the project root:

```bash
make
```

Produces `output/quotes.ko` (Kbuild `MO=output`).

```bash
make clean
```

## Deploy

Load and set device permissions (requires root):

```bash
make install
```

Equivalent manual steps:

```bash
sudo insmod output/quotes.ko
sudo chmod 660 /dev/quotes
```

Confirm:

```bash
lsmod | grep quotes
ls -l /dev/quotes
dmesg | tail
```

You should see `quotes: /dev/quotes ready`.

Reload after rebuilding:

```bash
make reload
```

Unload:

```bash
make uninstall
# or: sudo rmmod quotes
```

## Quick test (`test_cli`)

Build the small userspace smoke tool:

```bash
make test
```

Run (module must be loaded; configure instruments before reads will succeed):

```bash
sudo ./output/test_cli
```

`test_cli` opens `/dev/quotes`, programs one instrument (`SBER`, 250.00 start price, 10 bps volatility, 500 ms interval) via `QUOTES_SET_INSTRUMENTS`, then prints ten ticks.

## Userspace daemon (optional)

```bash
make userspace
```

Builds `output/quotes_daemon` when `userspace/quotes_daemon.c` is present.

## Legacy test suite

The `test/` directory contains an older C test harness written for the previous `stockfeed` JSON device (`/dev/stockfeed`). It is **not** wired into the root `Makefile` and does not match the current `quotes` module. Use `make test` / `test_cli` for smoke testing until `test/` is updated.

## Project layout

```
making-quotes/
├── quotes.c           # kernel module
├── quotes.h           # shared tick/ioctl definitions
├── Makefile
├── test_cli.c         # userspace smoke tool (make test)
├── output/            # build artifacts (quotes.ko, test_cli, …)
├── userspace/         # optional daemon source (make userspace)
└── test/              # legacy stockfeed tests (out of date)
    ├── Makefile
    ├── test_*.c
    └── output/        # test build artifacts (gitignored)
```

## License

GPL-2.0 (see `quotes.c`, `quotes.h`).
