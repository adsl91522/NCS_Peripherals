/*
 * Browan Communications Inc.
 *
 * Uart functions.
 */
#include <zephyr.h>
#include <device.h>
#include <console/console.h>
#include <console/tty.h>
#include <drivers/uart.h>

#include "usart.h"

static struct tty_serial *tty;
static const struct device *uart_dev;

enum
{
    RX_ON = (1 << 0),
    TX_ON = (1 << 1),
};

static struct
{
    unsigned int on;
    unsigned int br;
    usart_rx_func rx;
    void *rxarg;
    usart_tx_func tx;
    void *txarg;
} usart;

static void usart_on(unsigned int flag)
{
    usart.on |= flag;
}

static void usart_off(unsigned int flag)
{
    usart.on &= ~flag;
}

static void rx_on(unsigned int noirq)
{
    // int key;
    // turn on usart
    usart_on(RX_ON);
    if (noirq == 0)
    {
        //key = irq_lock();
        uart_irq_rx_enable(uart_dev);
        //irq_unlock(key);
    }
}

static void rx_off(void)
{
    // int key;
    // deconfigure I/O line
    //key = irq_lock();
    uart_irq_rx_disable(uart_dev);
    //irq_unlock(key);
    // turn off usart
    usart_off(RX_ON);
}

static void tx_on(void)
{
    // int key;
    // turn on usart
    usart_on(TX_ON);
    //key = irq_lock();
    uart_irq_tx_enable(uart_dev);
    //irq_unlock(key);
}

static void tx_off(void)
{
    // int key;
    // turn off usart
    //key = irq_lock();
    uart_irq_tx_disable(uart_dev);
    //irq_unlock(key);
    usart_off(TX_ON);
}

int uart_set_rx_buf(void *buf, size_t size)
{
    uart_irq_rx_disable(tty->uart_dev);
    tty->rx_ringbuf = buf;
    tty->rx_ringbuf_sz = size;

    if (size > 0)
    {
        k_sem_init(&tty->rx_sem, 0, UINT_MAX);
        uart_irq_rx_enable(tty->uart_dev);
    }
    return 0;
}

int uart_set_tx_buf(void *buf, size_t size)
{
    //printk("uart_set_tx_buf\r\n");
    uart_irq_tx_disable(tty->uart_dev);
    //printk("uart_set_tx_buf 1\r\n");
    tty->tx_ringbuf = buf;
    tty->tx_ringbuf_sz = size;

    k_sem_init(&tty->tx_sem, size - 1, UINT_MAX);
    //printk("uart_set_tx_buf 2\r\n");
    /* New buffer is initially empty, no need to re-enable interrupts,
     * it will be done when needed (on first output char).
     */
    return 0;
}

static struct k_work rx_irq_work;
int rx_ch = 0;
static void usart_rx_cb(struct k_work *item)
{
    printk("usart_rx_cb\r\n");
    int key;
    key = irq_lock();
    usart.rx(rx_ch, NULL);
    irq_unlock(key);
}

// static int usart_rx(int ch, void *arg)
// {
//     printk("usart_rx\r\n");
//     k_work_submit(&rx_irq_work);
//     rx_ch = ch;
//     printk("rx_ch=%02x\r\n", rx_ch);
// }

void usart_irq(const struct device *dev, void *user_data)
{
    // struct tty_serial *tty = user_data;
    int key;
    key = irq_lock();

    uart_irq_update(dev);

    if (uart_irq_rx_ready(dev))
    {
        uint8_t c;
        if (uart_fifo_read(dev, &c, 1) == 0)
        {
        }
        else
        {
            if (usart.rx(c, usart.rxarg) != USART_CONTINUE) // done
            {
                rx_off();
            }
        }
    }

    if (uart_irq_tx_ready(dev))
    {
        int ch;
        if ((ch = usart.tx(USART_CONTINUE, usart.txarg)) < 0)
        {
            //uart_irq_tx_disable(dev);
            tx_off();
            usart.tx(USART_DONE, usart.txarg);
        }
        else
        {
            uart_fifo_fill(dev, (uint8_t*)&ch, 1);
        }
    }
    irq_unlock(key);
}

int usart_tty_init(struct tty_serial *tty, const struct device *uart_dev)
{
    if (!uart_dev)
    {
        return -ENODEV;
    }

    tty->uart_dev = uart_dev;

    /* We start in unbuffer mode. */
    tty->rx_ringbuf = NULL;
    tty->rx_ringbuf_sz = 0U;
    tty->tx_ringbuf = NULL;
    tty->tx_ringbuf_sz = 0U;

    tty->rx_get = tty->rx_put = tty->tx_get = tty->tx_put = 0U;

    tty->rx_timeout = SYS_FOREVER_MS;
    tty->tx_timeout = SYS_FOREVER_MS;

    uart_irq_callback_user_data_set(uart_dev, usart_irq, tty);

    return 0;
}

int usart_init(void)
{
    usart.on = 0;
    int ret;

    uart_dev = device_get_binding("UART_1");
    ret = tty_init(tty, uart_dev);

    if (ret)
    {
        printk("usart tty init error.\r\n");
        return ret;
    }
    uart_irq_callback_user_data_set(uart_dev, usart_irq, tty);
    k_work_init(&rx_irq_work, usart_rx_cb);
    return 0;
}

void usart_cfg(unsigned int br)
{
    usart.br = br;
}

void usart_recv(usart_rx_func rx, void *arg, const void *buf, unsigned int n)
{
    usart.rx = rx;
    usart.rxarg = arg;
    rx_on(0);
}

void usart_abort_recv(void)
{
    if (usart.on & RX_ON)
    {
        rx_off();
        usart.rx(USART_ERROR, usart.rxarg);
    }
}

void usart_send(usart_tx_func tx, void *arg, const void *buf, unsigned int n)
{
    usart.tx = tx;
    usart.txarg = arg;
    tx_on();
}

int usart_wait_silence(int silence_ticks, int timeout_ticks)
{
    ostime_t deadline = k_uptime_get() + timeout_ticks;
    ostime_t threshold = k_uptime_get() + silence_ticks;
    int retval = 0;
    rx_on(1);
    while (1)
    {
        if (uart_irq_is_pending(uart_dev))
        {
            threshold = k_uptime_get() + silence_ticks;
        }
        if ((deadline - k_uptime_get()) < 0)
        {
            retval = -1;
            break;
        }
        if ((threshold - k_uptime_get()) < 0)
        {
            retval = 0;
            break;
        }
    }
    rx_off();
    return retval;
}
