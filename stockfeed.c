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

#define DEVICE_NAME "stockfeed"
#define MAX_SYMBOL_LEN 16
#define READ_BUF_LEN 128

MODULE_LICENSE("GPL");
MODULE_AUTHOR("krevetkot");
MODULE_VERSION("1.0");

struct stock_quote {
    char symbol[MAX_SYMBOL_LEN];
    long long price_micros;
    long long action_ts;
};

struct stock_state {
    char symbol[MAX_SYMBOL_LEN];
    struct mutex lock;
};

static struct stock_state g_state = {
    .symbol = "AAPL",
};

static void generate_quote_stub(struct stock_quote *q, const char *symbol)
{
    struct timespec64 ts;

    ktime_get_real_ts64(&ts);

    strscpy(q->symbol, symbol, sizeof(q->symbol));
    q->price_micros = 123450000LL; /* 123.450000 */
    q->action_ts = ts.tv_sec;
}

static ssize_t stockfeed_read(struct file *file, char __user *buf,
                              size_t len, loff_t *ppos)
{
    char out[READ_BUF_LEN];
    char symbol[MAX_SYMBOL_LEN];
    struct stock_quote q;
    long long abs_price;
    long long int_part;
    long long frac_part;
    bool neg = false;
    int out_len;

    mutex_lock(&g_state.lock);
    strscpy(symbol, g_state.symbol, sizeof(symbol));
    mutex_unlock(&g_state.lock);

    generate_quote_stub(&q, symbol);

    if (q.price_micros < 0) {
        neg = true;
        abs_price = -q.price_micros;
    } else {
        abs_price = q.price_micros;
    }

    int_part = div_s64(abs_price, 1000000LL);
    frac_part = abs_price % 1000000LL;

    out_len = scnprintf(
        out, sizeof(out),
        "{\"symbol\":\"%s\",\"price\":%s%lld.%06lld,\"action_ts\":%lld}\n",
        q.symbol,
        neg ? "-" : "",
        int_part,
        frac_part,
        q.action_ts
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

    mutex_init(&g_state.lock);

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