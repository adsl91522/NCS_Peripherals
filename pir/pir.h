#ifndef _pir_h_
#define _pir_h_

#include <logging/log.h>
#include <zephyr.h>
#include <device.h>
#include <drivers/counter.h>
#include <sys/printk.h>
#include <drivers/gpio.h>

typedef void (*osjobcb_t) (void);
void pir_tim_irq (const struct device *counter_dev,
				      uint8_t chan_id, uint32_t ticks,
				      void *user_data);

static void tmr_start (void);
static void tmr_stop (void);
static void tmr_set (unsigned int cycle_us);
static void idle_serin (void);
static void reset_dlink (void);
static inline void addbit (unsigned int* pval, unsigned int bit);
static void do_callback (void);
int TXN_PIN (int pin, int type, int duration, unsigned int config);
void pir_config (unsigned int config, osjobcb_t cb);
void pir_readout (osjobcb_t cb);
void pir_get (unsigned int* pconfig, unsigned int* pstatus);
void pir_init (void);
void pir_config_init (void);

#endif