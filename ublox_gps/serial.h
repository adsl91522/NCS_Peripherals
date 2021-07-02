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
#ifndef _serial_h_
#define _serial_h_

#include <zephyr.h>
#include "usart.h"

void serial_tx(const void *buf, unsigned int n, osjobcb_t complete);
void serial_rx(void *buf, unsigned int bufsz, ostime_t burst_silence, ostime_t timeout, osjobcb_t complete);
void serial_tx_rx(const void *txbuf, unsigned int txn,
                  void *rxbuf, unsigned int rxbufsz,
                  ostime_t burst_silence, ostime_t timeout, osjobcb_t complete);
unsigned int serial_rx_count(void);

#endif //_serial_h_
