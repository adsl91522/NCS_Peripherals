/*
 * Browan Communications Inc.
 *
 * Uart functions.
 */
#ifndef __USART_H__
#define __USART_H__

#define USART_CONTINUE 0
#define USART_DONE -1
#define USART_ERROR -1

typedef int32_t ostime_t;
typedef void (*osjobcb_t)(void);
typedef int (*usart_rx_func)(int ch, void *arg);
typedef int (*usart_tx_func)(int status, void *arg);

int usart_init(void);
void usart_recv(usart_rx_func rx, void *arg, const void *buf, unsigned int n);
void usart_abort_recv(void);
void usart_send(usart_tx_func tx, void *arg, const void *buf, unsigned int n);

#endif //__USART_H__
