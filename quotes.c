// SPDX-License-Identifier: GPL-2.0
//
// quotes.c — эмулятор биржевых котировок
//
#include <linux/hrtimer.h>
#include <linux/ktime.h>
#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/fs.h>
#include <linux/miscdevice.h>
#include <linux/uaccess.h>
#include <linux/mutex.h>
#include <linux/spinlock.h>
#include <linux/string.h>
#include <linux/timekeeping.h>
#include <linux/random.h>
#include <linux/hrtimer.h>
#include <linux/ktime.h>
#include <linux/wait.h>
#include <linux/slab.h>
#include <linux/atomic.h>
#include <linux/uio.h>

#include "quotes.h"

MODULE_LICENSE("GPL");
MODULE_AUTHOR("krevetkot");
MODULE_VERSION("2.0");
MODULE_DESCRIPTION("Quote feed driver — binary packed ticks, /dev/quotes");

/* ------------------------------------------------------------------ */
/*  Внутренние константы                                                */
/* ------------------------------------------------------------------ */

/*
 * Кольцевой буфер тиков на каждый инструмент.
 * Размер — степень двойки, чтобы обёртка работала через &.
 */
#define RING_SIZE  256   /* должна быть степень двойки */
#define RING_MASK  (RING_SIZE - 1)

/* Тик считается stale, если старше этого (в наносекундах) */
#define STALE_NS   (500 * NSEC_PER_MSEC) /* 500 мс */

/* ------------------------------------------------------------------ */
/*  Состояние одного инструмента (приватно для модуля)                 */
/* ------------------------------------------------------------------ */

struct instrument_state {
	/* конфигурация (защищена instruments_mutex) */
	bool            active;
	__u32           id;
	char            ticker[8];
	__s64           price_micro;
	__u32           vol_bps;
	__u32           interval_ms;

	/* таймер генерации */
	struct hrtimer  timer;

	/* кольцевой буфер тиков (защищён ring_lock) */
	spinlock_t      ring_lock;
	struct quote_tick ring[RING_SIZE];
	unsigned int    head;
	unsigned int    tail;
};

/* ------------------------------------------------------------------ */
/*  Глобальное состояние модуля                                         */
/* ------------------------------------------------------------------ */

static struct instrument_state g_instruments[MAX_INSTRUMENTS];
static DEFINE_MUTEX(instruments_mutex);

static DECLARE_WAIT_QUEUE_HEAD(ticks_wq);

static atomic64_t g_total_ticks   = ATOMIC64_INIT(0);
static atomic64_t g_ticks_dropped = ATOMIC64_INIT(0);
static ktime_t    g_start_time;

/* ------------------------------------------------------------------ */
/*  Генерация цены (геометрическое броуновское движение)                */
/* ------------------------------------------------------------------ */

/*
 * rand_signed() — случайное знаковое число в [-amplitude, +amplitude].
 */
static __s64 rand_signed(__s64 amplitude)
{
	u32 r;
	__s64 span;

	if (amplitude <= 0)
		return 0;

	r = get_random_u32();
	span = 2 * amplitude + 1;
	return (__s64)(r % (u64)span) - amplitude;
}

/*
 * rand_unsigned() — случайное беззнаковое число в [0, +amplitude].
 */
static __s64 rand_unsigned(__s64 amplitude)
{
	__s64 sign_rand = rand_signed(amplitude);
	return sign_rand < 0 ? -sign_rand : sign_rand;
}

/*
 * next_price() — один шаг GBM.
 * vol_bps: 1 bps = 0.01% = 100 ppm.
 */
static __s64 next_price(__s64 price, __u32 vol_bps)
{
	__s64 vol_ppm = (__s64)vol_bps * 100LL;
	__s64 shock   = rand_signed(vol_ppm);
	__s64 delta   = div_s64(price * shock, 1000000LL);
	__s64 result  = price + delta;

	if (result < 1LL)
		result = 1LL;
	return result;
}

static void make_spread(__s64 price,  __s64 spread_divident, __s64 spread_divisor, __s64 *low, __s64 *high)
{
	__s64 spread_amplitude = div_s64(price * spread_divident, spread_divisor);
	if (spread_amplitude < 1)
		spread_amplitude = 1;

	*low = price - rand_unsigned(spread_amplitude);
	*high = price + rand_unsigned(spread_amplitude);
}

/* ------------------------------------------------------------------ */
/*  Таймер                                                              */
/* ------------------------------------------------------------------ */

static enum hrtimer_restart timer_callback(struct hrtimer *timer)
{
	struct instrument_state *inst =
		container_of(timer, struct instrument_state, timer);
	struct quote_tick tick;
	unsigned int next_head;
	bool dropped = false;

	mutex_lock(&instruments_mutex);
	if (!inst->active) {
		mutex_unlock(&instruments_mutex);
		return HRTIMER_NORESTART;
	}

	inst->price_micro = next_price(inst->price_micro, inst->vol_bps);

	tick.instrument_id = inst->id;
	memcpy(tick.ticker, inst->ticker, 8);
	tick.timestamp_ns  = ktime_get_ns();
	tick.price_micro   = inst->price_micro;
	tick.volume        = (get_random_u32() % 1000) + 1;
	make_spread(tick.price_micro, 5LL, 10000LL, &tick.bid_micro, &tick.ask_micro);
	tick.flags = 0;

	/* Generate open/close with 1% spread */
	__s64 open_low, open_high;
	make_spread(tick.price_micro, 1LL, 100LL, &open_low, &open_high);
	tick.open_micro = open_low;
	tick.close_micro = open_high;

	/* For 40% of ticks, ensure close <= open (downtrend) */
	if ((get_random_u32() % 100) < 40) {
		tick.close_micro ^= tick.open_micro;
		tick.open_micro ^= tick.close_micro;
		tick.close_micro ^= tick.open_micro;
	}

	/* Generate low/high with 3% spread */
	make_spread(tick.price_micro, 3LL, 100LL, &tick.low_micro, &tick.high_micro);

	mutex_unlock(&instruments_mutex);

	spin_lock(&inst->ring_lock);
	next_head = (inst->head + 1) & RING_MASK;
	if (next_head == inst->tail) {
		inst->tail = (inst->tail + 1) & RING_MASK;
		dropped = true;
	}
	inst->ring[inst->head] = tick;
	inst->head = next_head;
	spin_unlock(&inst->ring_lock);

	atomic64_inc(&g_total_ticks);
	if (dropped)
		atomic64_inc(&g_ticks_dropped);

	wake_up_interruptible(&ticks_wq);

	hrtimer_forward_now(timer, ms_to_ktime(inst->interval_ms));
	return HRTIMER_RESTART;
}

/* ------------------------------------------------------------------ */
/*  Запуск/остановка таймеров                                           */
/* ------------------------------------------------------------------ */

static void start_timer(struct instrument_state *inst)
{
	hrtimer_setup(&inst->timer, timer_callback,
		      CLOCK_MONOTONIC, HRTIMER_MODE_REL);

	hrtimer_start(&inst->timer, ms_to_ktime(inst->interval_ms),
		      HRTIMER_MODE_REL);
}

static void stop_timer(struct instrument_state *inst)
{
	hrtimer_cancel(&inst->timer);
}

/* ------------------------------------------------------------------ */
/*  file_operations                                                     */
/* ------------------------------------------------------------------ */

static int quotes_open(struct inode *inode, struct file *file)
{
	pr_info("quotes: opened\n");
	return 0;
}

static int quotes_release(struct inode *inode, struct file *file)
{
	pr_info("quotes: closed\n");
	return 0;
}

/*
 * quotes_read() — блокирующее чтение одного тика.
 *
 * Ждёт на wait_queue пока не появится свежий (не stale) тик
 * хотя бы в одном из активных инструментов.
 */
static ssize_t quotes_read(struct file *file, char __user *buf,
			   size_t len, loff_t *ppos)
{
	struct quote_tick tick;
	bool found;
	int i, ret;
	__s64 now_ns, age_ns;

	if (len < sizeof(struct quote_tick))
		return -EINVAL;

	ret = wait_event_interruptible(ticks_wq, ({
		found = false;
		now_ns = ktime_get_ns();
		for (i = 0; i < MAX_INSTRUMENTS && !found; i++) {
			struct instrument_state *inst = &g_instruments[i];
			spin_lock(&inst->ring_lock);
			if (inst->active && inst->head != inst->tail) {
				age_ns = now_ns - inst->ring[inst->tail].timestamp_ns;
				if (age_ns > STALE_NS) {
					inst->tail = (inst->tail + 1) & RING_MASK;
					atomic64_inc(&g_ticks_dropped);
					spin_unlock(&inst->ring_lock);
					continue;
				}
				tick = inst->ring[inst->tail];
				inst->tail = (inst->tail + 1) & RING_MASK;
				found = true;
			}
			spin_unlock(&inst->ring_lock);
		}
		found;
	}));

	if (ret)
		return ret;

	if (copy_to_user(buf, &tick, sizeof(tick)))
		return -EFAULT;

	return sizeof(struct quote_tick);
}

static long quotes_ioctl(struct file *file, unsigned int cmd,
			 unsigned long arg)
{
	int i;

	switch (cmd) {

	case QUOTES_SET_INSTRUMENTS: {
		struct set_instruments_arg *cfg;

		cfg = kmalloc(sizeof(*cfg), GFP_KERNEL);
		if (!cfg)
			return -ENOMEM;

		if (copy_from_user(cfg, (void __user *)arg, sizeof(*cfg))) {
			kfree(cfg);
			return -EFAULT;
		}

		if (cfg->count > MAX_INSTRUMENTS) {
			kfree(cfg);
			return -EINVAL;
		}

		mutex_lock(&instruments_mutex);

		for (i = 0; i < MAX_INSTRUMENTS; i++) {
			if (g_instruments[i].active) {
				g_instruments[i].active = false;
				mutex_unlock(&instruments_mutex);
				stop_timer(&g_instruments[i]);
				mutex_lock(&instruments_mutex);
			}
		}

		for (i = 0; i < MAX_INSTRUMENTS; i++) {
			spin_lock(&g_instruments[i].ring_lock);
			g_instruments[i].head = 0;
			g_instruments[i].tail = 0;
			spin_unlock(&g_instruments[i].ring_lock);
		}

		for (i = 0; i < (int)cfg->count; i++) {
			struct instrument_state  *inst = &g_instruments[i];
			const struct instrument_cfg *c = &cfg->instruments[i];

			inst->id          = c->id;
			memcpy(inst->ticker, c->ticker, 8);
			inst->ticker[7]   = '\0';
			inst->price_micro = c->start_price_micro;
			inst->vol_bps     = c->volatility_bps;
			inst->interval_ms = c->interval_ms ? c->interval_ms : 100;
			inst->active      = true;
		}

		mutex_unlock(&instruments_mutex);

		for (i = 0; i < (int)cfg->count; i++)
			start_timer(&g_instruments[i]);

		pr_info("quotes: SET_INSTRUMENTS count=%u\n", cfg->count);
		kfree(cfg);
		return 0;
	}

	case QUOTES_GET_STATS: {
		struct driver_stats stats;
		ktime_t now = ktime_get();

		stats.total_ticks   = atomic64_read(&g_total_ticks);
		stats.ticks_dropped = atomic64_read(&g_ticks_dropped);
		stats.uptime_sec    = ktime_to_ns(ktime_sub(now, g_start_time))
				      / NSEC_PER_SEC;

		if (copy_to_user((void __user *)arg, &stats, sizeof(stats)))
			return -EFAULT;
		return 0;
	}

	case QUOTES_RESET: {
		mutex_lock(&instruments_mutex);
		for (i = 0; i < MAX_INSTRUMENTS; i++) {
			if (g_instruments[i].active) {
				mutex_unlock(&instruments_mutex);
				stop_timer(&g_instruments[i]);
				mutex_lock(&instruments_mutex);

				spin_lock(&g_instruments[i].ring_lock);
				g_instruments[i].head = 0;
				g_instruments[i].tail = 0;
				spin_unlock(&g_instruments[i].ring_lock);

				start_timer(&g_instruments[i]);
			}
		}
		atomic64_set(&g_total_ticks, 0);
		atomic64_set(&g_ticks_dropped, 0);
		mutex_unlock(&instruments_mutex);
		pr_info("quotes: RESET\n");
		return 0;
	}

	case QUOTES_SET_SEED: {
		/*
		 * Ядерный PRNG не поддерживает произвольный seed напрямую.
		 * add_device_randomness() подмешивает значение в пул энтропии.
		 */
		__u64 seed;
		if (copy_from_user(&seed, (void __user *)arg, sizeof(seed)))
			return -EFAULT;
		add_device_randomness(&seed, sizeof(seed));
		pr_info("quotes: SET_SEED seed=%llu\n", seed);
		return 0;
	}

	default:
		return -ENOTTY;
	}
}

/* ------------------------------------------------------------------ */
/*  Регистрация устройства                                              */
/* ------------------------------------------------------------------ */

static const struct file_operations quotes_fops = {
	.owner          = THIS_MODULE,
	.open           = quotes_open,
	.release        = quotes_release,
	.read           = quotes_read,
	.unlocked_ioctl = quotes_ioctl,
};

static struct miscdevice quotes_miscdev = {
	.minor = MISC_DYNAMIC_MINOR,
	.name  = DEVICE_NAME,
	.fops  = &quotes_fops,
	.mode  = 0660,
};

/* ------------------------------------------------------------------ */
/*  init / exit                                                         */
/* ------------------------------------------------------------------ */

static int __init quotes_init(void)
{
	int i, ret;

	g_start_time = ktime_get();

	for (i = 0; i < MAX_INSTRUMENTS; i++) {
		memset(&g_instruments[i], 0, sizeof(g_instruments[i]));
		spin_lock_init(&g_instruments[i].ring_lock);
		g_instruments[i].active = false;
	}

	ret = misc_register(&quotes_miscdev);
	if (ret) {
		pr_err("quotes: failed to register /dev/quotes: %d\n", ret);
		return ret;
	}

	pr_info("quotes: /dev/quotes ready (tick size=%zu bytes)\n",
		sizeof(struct quote_tick));
	return 0;
}

static void __exit quotes_exit(void)
{
	int i;

	for (i = 0; i < MAX_INSTRUMENTS; i++) {
		if (g_instruments[i].active) {
			g_instruments[i].active = false;
			stop_timer(&g_instruments[i]);
		}
	}

	misc_deregister(&quotes_miscdev);
	pr_info("quotes: unloaded\n");
}

module_init(quotes_init);
module_exit(quotes_exit);
