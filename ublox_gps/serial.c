/*     _____                _        __     _
 *    /__   \_ __ __ _  ___| | __ /\ \ \___| |_
 *      / /\/ '__/ _` |/ __| |/ //  \/ / _ \ __|
 *     / /  | | | (_| | (__|   '/ /\  /  __/ |_
 *     \_\  |_|  \__,_|\___|_|\_\_\ \_\\___|\__|
 *
 * Copyright (c) 2016-2018 Trackio International AG
 * All rights reserved.
 *
 */

#include "serial.h"

// Serial port API

static void rx_timeout_func(struct k_timer *timer_id);
K_TIMER_DEFINE(rx_timeout_timer, rx_timeout_func, NULL);

static void start_rx(void); // fwd decl

// ------------------------------------------------
// TX

enum
{
    FLAG_TXRX = (1 << 0),
};

static struct
{
    unsigned int flags;
    const unsigned char *ptr;
    unsigned int n;
    osjobcb_t cb;
} tx;

static int tx_cb(int status, void *arg)
{
    switch (status)
    {
    case USART_CONTINUE:
        if (tx.n)
        {
            tx.n -= 1;
            return *tx.ptr++;
        }
        break;
    case USART_DONE:
        if (tx.flags & FLAG_TXRX)
        {
            start_rx();
        }
        else if (tx.cb)
        {
            //os_setCallback(&tx.job, tx.cb);
            tx.cb();
        }
        break;
    default:
        printk("tx_cb ASSERT\r\n");
    }
    return USART_DONE;
}

static void setup_tx(const void *buf, unsigned int n, osjobcb_t complete, unsigned int flags)
{
    //ASSERT(tx.n == 0);
    tx.ptr = buf;
    tx.n = n;
    tx.cb = complete;
    tx.flags = flags;
    //uart_set_tx_buf(buf,n);
}

static void start_tx(void)
{
    usart_send(tx_cb, NULL, tx.ptr, tx.n);
}

void serial_tx(const void *buf, unsigned int n, osjobcb_t complete)
{
    setup_tx(buf, n, complete, 0);
    start_tx();
}

// ------------------------------------------------
// RX

static struct
{
    unsigned char *ptr;
    unsigned int n;
    unsigned int max;
    ostime_t deadline;
    ostime_t silence;
    //osjob_t job;
    osjobcb_t cb;
} rx;

static void rx_timeout_func(struct k_timer *timer_id)
{
    usart_abort_recv(); // this will call rx_cb() if USART is active
}

static int rx_cb(int status, void *arg)
{
    __disable_irq();
    // ostime_t next = 0;
    if (status >= 0)
    {
        rx.ptr[rx.n++] = status;
    }
    if (status < 0 || rx.n == rx.max)
    {
        rx.max = 0; // signals no RX in progress
        rx.cb();    //cfg_ack_wait
        __enable_irq();
        return USART_DONE;
    }
    else
    {
        ostime_t now = k_uptime_get();
        ostime_t dd = (rx.deadline - now);
        if (rx.silence < dd)
        {
            dd = rx.silence;
        }
        //os_setTimedCallback(&rx.job, now + dd, rx_timeout);
        k_timer_start(&rx_timeout_timer, K_MSEC(100), K_MSEC(0));
        __enable_irq();
        return USART_CONTINUE;
    }
}

static void setup_rx(void *buf, unsigned int bufsz, ostime_t burst_silence, ostime_t timeout, osjobcb_t complete)
{
    //ASSERT(rx.max == 0);
    rx.ptr = buf;
    rx.n = 0;
    rx.max = bufsz;
    rx.deadline = timeout;
    rx.silence = burst_silence ?: timeout;
    rx.cb = complete;
    //uart_set_rx_buf(buf,bufsz);
}

static void start_rx(void)
{
    // ostime_t now = 0, tmp = 0;
    ostime_t now = 0;
    now = k_uptime_get();
    rx.deadline = now + rx.deadline;
    //os_setTimedCallback(&rx.job, rx.deadline, rx_timeout);
    k_timer_start(&rx_timeout_timer, K_MSEC(1200), K_MSEC(0));
    usart_recv(rx_cb, NULL, rx.ptr, rx.max);
}

void serial_rx(void *buf, unsigned int bufsz, ostime_t burst_silence, ostime_t timeout, osjobcb_t complete)
{
    setup_rx(buf, bufsz, burst_silence, timeout, complete);
    start_rx();
}

unsigned int serial_rx_count(void)
{
    return rx.n;
}

// ------------------------------------------------
// Combined TX/RX

void serial_tx_rx(const void *txbuf, unsigned int txn,
                  void *rxbuf, unsigned int rxbufsz, ostime_t burst_silence, ostime_t timeout, osjobcb_t complete)
{
    //printk("setup_tx\r\n");
    setup_tx(txbuf, txn, NULL, FLAG_TXRX);
    //printk("setup_rx\r\n");
    setup_rx(rxbuf, rxbufsz, burst_silence, timeout, complete);
    //printk("start_tx\r\n");
    start_tx();
    //printk("start_tx 1\r\n");
}
