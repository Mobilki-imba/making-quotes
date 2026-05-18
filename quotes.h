/* SPDX-License-Identifier: GPL-2.0 */
/*
 * quotes.h — публичный интерфейс драйвера /dev/quotes
 *
 * Включается как ядром (kernel module), так и userspace-клиентами.
 * Контракт A: бинарный поток struct quote_tick через /dev/quotes.
 */
#ifndef QUOTES_H
#define QUOTES_H

#ifdef __KERNEL__
#include <linux/types.h>
#include <linux/ioctl.h>
#else
#include <linux/types.h>   /* __u32, __s64, __u64 */
#include <sys/ioctl.h>
#ifndef __packed
#define __packed __attribute__((packed))
#endif
#endif

#define DEVICE_NAME     "quotes"
#define MAX_INSTRUMENTS 32

/*
 * quote_tick — то, что читает userspace через read().
 * __packed гарантирует отсутствие padding'а: размер всегда 84 байта.
 *
 *   4 + 8 + 8 + 8 + 4 + 8 + 8 + 4 + 8 + 8 + 8 + 8 = 84
 */
struct quote_tick {
	__u32 instrument_id;   /* 0..MAX_INSTRUMENTS-1          */
	char  ticker[8];       /* "SBER\0", ASCII               */
	__s64 timestamp_ns;    /* CLOCK_MONOTONIC, наносекунды  */
	__s64 price_micro;     /* цена × 1 000 000              */
	__u32 volume;          /* объём тика                    */
	__s64 bid_micro;       /* лучший bid × 1 000 000        */
	__s64 ask_micro;       /* лучший ask × 1 000 000        */
	__u32 flags;           /* зарезервировано, = 0          */
	__s64 open_micro;      /* открытие периода × 1 000 000  */
	__s64 close_micro;     /* закрытие периода × 1 000 000  */
	__s64 low_micro;       /* минимум периода × 1 000 000   */
	__s64 high_micro;      /* максимум периода × 1 000 000  */
} __packed;

/* Конфигурация одного инструмента для QUOTES_SET_INSTRUMENTS */
struct instrument_cfg {
	__u32 id;
	char  ticker[8];
	__s64 start_price_micro;  /* стартовая цена × 1 000 000        */
	__u32 volatility_bps;     /* волатильность в базисных пунктах  */
	__u32 interval_ms;        /* частота обновления, мс            */
};

/* Аргумент QUOTES_SET_INSTRUMENTS */
struct set_instruments_arg {
	__u32                count;
	struct instrument_cfg instruments[MAX_INSTRUMENTS];
};

/* Аргумент QUOTES_GET_STATS */
struct driver_stats {
	__u64 total_ticks;
	__u64 ticks_dropped;
	__u64 uptime_sec;
};

/* ioctl-команды */
#define QUOTES_IOC_MAGIC        'Q'
#define QUOTES_SET_INSTRUMENTS  _IOW(QUOTES_IOC_MAGIC, 1, struct set_instruments_arg)
#define QUOTES_GET_STATS        _IOR(QUOTES_IOC_MAGIC, 2, struct driver_stats)
#define QUOTES_RESET            _IO (QUOTES_IOC_MAGIC, 3)
#define QUOTES_SET_SEED         _IOW(QUOTES_IOC_MAGIC, 4, __u64)

#endif /* QUOTES_H */
