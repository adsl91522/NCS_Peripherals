/*
 * Browan Communications Inc.
 *
 *
 */

#include <zephyr.h>
#include "serial.h"
#include "usart.h"
#include "ublox.h"
#include "common_util.h"

static struct
{
    unsigned int flags;

    // UART buffer / state
    unsigned char *buf;
    unsigned int bufsz;
    int us, i, n;

    // job / callback / return value
    //osjob_t* job; // need this for irq handlers
    osjobcb_t cb;
    int retval;
} ubx;

void ubx_crc(unsigned char *buf, int len, unsigned char *crc)
{
    unsigned char cka = 0, ckb = 0;
    while (len-- > 0)
    {
        cka += *buf++;
        ckb += cka;
    }
    crc[0] = cka;
    crc[1] = ckb;
}

void ubx_u1(unsigned char **pbuf, unsigned int v)
{
    *(*pbuf)++ = v;
}

void ubx_u2(unsigned char **pbuf, unsigned int v)
{
    *(*pbuf)++ = v;
    *(*pbuf)++ = v >> 8;
}

void ubx_u4(unsigned char **pbuf, unsigned int v)
{
    *(*pbuf)++ = v;
    *(*pbuf)++ = v >> 8;
    *(*pbuf)++ = v >> 16;
    *(*pbuf)++ = v >> 24;
}

void ubx_add_crc(unsigned char *buf, int plen)
{
    ubx_crc(buf + 2, plen + 4, buf + 6 + plen);
}

unsigned int ubx_crc2(unsigned char *buf, int len)
{
    unsigned char crc[2];
    ubx_crc(buf, len, crc);
    return comm_util_rlsbf2(crc);
}

void ubx_hdr(unsigned char **pbuf, int cls, int id, int len)
{
    *(*pbuf)++ = 0xb5;
    *(*pbuf)++ = 0x62;
    *(*pbuf)++ = cls;
    *(*pbuf)++ = id;
    ubx_u2(pbuf, len);
}

int ubx_parse(unsigned char **pbuf, unsigned char *end, ubx_msg *msg)
{
    unsigned char *buf = *pbuf;
    for (int n = end - buf; n >= 8; buf++, n--)
    {
        unsigned int plen;
        if (buf[0] == 0xB5 && buf[1] == 0x62 && (plen = comm_util_rlsbf2(buf + 4)) <= (n - 8) && ubx_crc2(buf + 2, plen + 4) == comm_util_rlsbf2(buf + plen + 6))
        {
            msg->cls = buf[2];
            msg->id = buf[3];
            msg->payload = buf + 6;
            msg->plen = plen;
            *pbuf = buf + plen + 8;
            return UBX_OK;
        }
    }
    return UBX_ERROR;
}

// u-blox protocol state machine (cmd->response)
enum
{
    US_TX,
    US_RX_H1,
    US_RX_H2,
    US_RX_CIL,
    US_RX_DATA,
    US_RX_DONE,
};

// u-blox protocol flags
enum
{
    FLAG_CFG_SPEED = (1 << 0),  // increase baudrate before RX stage
    FLAG_CFG_ONEWAY = (1 << 1), // do not receive an answer
};

void ubx_init(unsigned char *buf, unsigned int bufsz)
{
    ubx.buf = buf;
    ubx.bufsz = bufsz;
    ubx.flags = 0;

    usart_init();
    //usart_cfg(USART_BR_9600);
}
