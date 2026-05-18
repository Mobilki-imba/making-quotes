#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <stdint.h>
#include <string.h>
#include <sys/ioctl.h>

#include "quotes.h"

int main(void)
{
    int fd = open("/dev/quotes", O_RDONLY);
    if (fd < 0) {
        perror("open");
        return 1;
    }

    struct set_instruments_arg cfg;
    memset(&cfg, 0, sizeof(cfg));

    cfg.count = 1;
    cfg.instruments[0].id = 0;
    strncpy(cfg.instruments[0].ticker, "SBER", 8);
    cfg.instruments[0].start_price_micro = 250000000; // 250.000000
    cfg.instruments[0].volatility_bps = 10;
    cfg.instruments[0].interval_ms = 500;

    if (ioctl(fd, QUOTES_SET_INSTRUMENTS, &cfg) < 0) {
        perror("ioctl SET_INSTRUMENTS");
        close(fd);
        return 1;
    }

    for (int i = 0; i < 10; i++) {
        struct quote_tick tick;

        ssize_t n = read(fd, &tick, sizeof(tick));
        if (n < 0) {
            perror("read");
            break;
        }

        printf("id=%u ticker=%s price=%.6f open=%.6f close=%.6f low=%.6f high=%.6f volume=%u bid=%.6f ask=%.6f\n",
               tick.instrument_id,
               tick.ticker,
               tick.price_micro / 1000000.0,
               tick.open_micro / 1000000.0,
               tick.close_micro / 1000000.0,
               tick.low_micro / 1000000.0,
               tick.high_micro / 1000000.0,
               tick.volume,
               tick.bid_micro / 1000000.0,
               tick.ask_micro / 1000000.0);
    }

    close(fd);
    return 0;
}
