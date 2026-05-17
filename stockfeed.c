// SPDX-License-Identifier: GPL-2.0
#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/fs.h>
#include <linux/miscdevice.h>
#include <linux/uaccess.h>
#include <linux/mutex.h>
#include <linux/string.h>
#include <linux/types.h>
#include <linux/timekeeping.h>
#include <linux/random.h>

#define DEVICE_NAME "stockfeed"
#define MAX_SYMBOL_LEN 16
#define READ_BUF_LEN 128

/*
 * Fixed-point conventions:
 * price_micros: price * 1,000,000
 * returns are in ppm (parts per million):
 *   1 ppm = 0.000001 = 0.0001%
 *   1000 ppm = 0.1%
 *   10000 ppm = 1%
 */

#define PRICE_FLOOR_MICROS      1000LL          /* 0.001000 */
#define DEFAULT_PRICE_MICROS    123450000LL     /* 123.450000 */

/*
 * Per-read drift and volatility.
 * These are deliberately moderate so the feed looks alive but not insane.
 *
 * drift_ppm      = +200 ppm  = +0.02% per tick
 * volatility_ppm = 5000 ppm = up to about 0.5% scale per tick
 */
#define DEFAULT_DRIFT_PPM       200LL
#define DEFAULT_VOL_PPM         5000LL

MODULE_LICENSE("GPL");
MODULE_AUTHOR("krevetkot");
MODULE_VERSION("1.0");
MODULE_DESCRIPTION("Synthetic stock feed with Monte Carlo-like price generation");

struct stock_state {
    char symbol[MAX_SYMBOL_LEN];
    long long price_micros;
    long long action_ts;
    long long drift_ppm;
    long long vol_ppm;
    struct mutex lock;
};

static struct stock_state g_state = {
    .symbol = "AAPL",
    .price_micros = DEFAULT_PRICE_MICROS,
    .action_ts = 0,
    .drift_ppm = DEFAULT_DRIFT_PPM,
    .vol_ppm = DEFAULT_VOL_PPM,
};

static long long rand_symmetric_ppm(long long amplitude_ppm)
{
    u32 r;
    long long span;

    if (amplitude_ppm <= 0)
        return 0;

    r = get_random_u32();

    /*
     * Uniform noise in [-amplitude_ppm, +amplitude_ppm]
     */
    span = 2 * amplitude_ppm + 1;
    return (long long)(r % span) - amplitude_ppm;
}

static void generate_quote_monte_carlo(struct stock_state *st)
{
    struct timespec64 ts;
    long long shock_ppm;
    long long total_return_ppm;
    long long delta;

    /*
     * Monte Carlo step:
     *   return = drift + random shock
     *   price_next = price * (1 + return)
     *
     * Using ppm:
     *   delta = price * total_return_ppm / 1,000,000
     */
    shock_ppm = rand_symmetric_ppm(st->vol_ppm);
    total_return_ppm = st->drift_ppm + shock_ppm;

    delta = div_s64(st->price_micros * total_return_ppm, 1000000LL);
    st->price_micros += delta;

    if (st->price_micros < PRICE_FLOOR_MICROS)
        st->price_micros = PRICE_FLOOR_MICROS;

    ktime_get_real_ts64(&ts);
    st->action_ts = ts.tv_sec;
}

static ssize_t stockfeed_read(struct file *file, char __user *buf,
                              size_t len, loff_t *ppos)
{
    char out[READ_BUF_LEN];
    char symbol[MAX_SYMBOL_LEN];
    long long price_micros;
    long long action_ts;
    long long abs_price;
    long long int_part;
    long long frac_part;
    bool neg = false;
    int out_len;

    mutex_lock(&g_state.lock);

    generate_quote_monte_carlo(&g_state);

    strscpy(symbol, g_state.symbol, sizeof(symbol));
    price_micros = g_state.price_micros;
    action_ts = g_state.action_ts;

    mutex_unlock(&g_state.lock);

    if (price_micros < 0) {
        neg = true;
        abs_price = -price_micros;
    } else {
        abs_price = price_micros;
    }

    int_part = div_s64(abs_price, 1000000LL);
    frac_part = abs_price % 1000000LL;

    out_len = scnprintf(
        out, sizeof(out),
        "{\"symbol\":\"%s\",\"price\":%s%lld.%06lld,\"action_ts\":%lld}\n",
        symbol,
        neg ? "-" : "",
        int_part,
        frac_part,
        action_ts
    );

    return simple_read_from_buffer(buf, len, ppos, out, out_len);
}

static int stockfeed_open(struct inode *inode, struct file *file)
{
    pr_info("stockfeed: device opened\n");
    return 0;
}

static int stockfeed_release(struct inode *inode, struct file *file)
{
    pr_info("stockfeed: device closed\n");
    return 0;
}

static const struct file_operations stockfeed_fops = {
    .owner = THIS_MODULE,
    .open = stockfeed_open,
    .release = stockfeed_release,
    .read = stockfeed_read
};

static struct miscdevice stockfeed_miscdev = {
    .minor = MISC_DYNAMIC_MINOR,
    .name = DEVICE_NAME,
    .fops = &stockfeed_fops,
    .mode = 0666,
};

static int __init stockfeed_init(void)
{
    int ret;
    struct timespec64 ts;

    mutex_init(&g_state.lock);
    ktime_get_real_ts64(&ts);
    g_state.action_ts = ts.tv_sec;

    ret = misc_register(&stockfeed_miscdev);
    if (ret) {
        pr_err("stockfeed: failed to register misc device: %d\n", ret);
        return ret;
    }

    pr_info("stockfeed: registered /dev/%s\n", DEVICE_NAME);
    return 0;
}

static void __exit stockfeed_exit(void)
{
    misc_deregister(&stockfeed_miscdev);
    pr_info("stockfeed: unloaded\n");
}

module_init(stockfeed_init);
module_exit(stockfeed_exit);