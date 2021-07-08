/*
 * Browan Communications Inc.
 *
 *
 */

#ifndef _ublox_h_
#define _ublox_h_

#define UBX_TIMEOUT K_MSEC(1500)

void ubx_hdr(unsigned char **pbuf, int cls, int id, int len);
void ubx_u1(unsigned char **pbuf, unsigned int v);
void ubx_u2(unsigned char **pbuf, unsigned int v);
void ubx_u4(unsigned char **pbuf, unsigned int v);
void ubx_crc(unsigned char *buf, int len, unsigned char *crc);
unsigned int ubx_crc2(unsigned char *buf, int len);
void ubx_add_crc(unsigned char *buf, int plen);

typedef struct
{
    union
    {
        uint16_t clsid; // (cls) | (id << 8)
        struct
        {
#if (__BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__)
            uint8_t cls, id;
#elif (__BYTE_ORDER__ == __ORDER_BIG_ENDIAN__)
            uint8_t id, cls;
#endif
        };
    };
    unsigned char *payload;
    unsigned int plen;
} ubx_msg;
int ubx_parse(unsigned char **pbuf, unsigned char *end, ubx_msg *msg);

#define UBX_MSG_SZ(plen) (6 + (plen) + 2)
#define UBX_MSG_PLEN(msg) (comm_util_rlsbf2(((unsigned char *)(msg)) + 4))

#define UBX_ACK 0x05

#define UBX_NAV_SOL 0x01, 0x06
#define UBX_NAV_PVT 0x01, 0x07
#define UBX_NAV_SAT 0x01, 0x35
#define UBX_RXM_PMREQ 0x02, 0x41
#define UBX_CFG_PRT 0x06, 0x00
#define UBX_CFG_MSG 0x06, 0x01
#define UBX_CFG_RST 0x06, 0x04
#define UBX_CFG_RXM 0x06, 0x11
#define UBX_CFG_NAV5 0x06, 0x24
#define UBX_CFG_NAVX5 0x06, 0x23
#define UBX_CFG_PM2 0x06, 0x3B
#define UBX_CFG_GNSS 0x06, 0x3E
#define UBX_MON_HW 0x0A, 0x09
#define UBX_MGA_GPS 0x13, 0x00
#define UBX_MGA_ANO 0x13, 0x20
#define UBX_MGA_INI 0x13, 0x40
#define UBX_MGA_ACK 0x13, 0x60

#define UBX_GNSS_GPS 0
#define UBX_GNSS_GALILEO 2
#define UBX_GNSS_BEIDOU 3
#define UBX_GNSS_GLONASS 6

#define _UBX_CLSID(cls, id) ((cls) | ((id) << 8))
#define _UBX_CLS(cls, id) (cls)
#define _UBX_ID(cls, id) (id)
#define UBX_CLS(clsid) _UBX_CLS(clsid)
#define UBX_ID(clsid) _UBX_ID(clsid)
#define UBX_CLSID(clsid) _UBX_CLSID(clsid)

enum
{
    UBX_OK = 0,
    UBX_ERROR = -1,
};

void ubx_init(unsigned char *buf, unsigned int bufsz);

int ubx_check_msg(int cls, int id, unsigned char **pbuf, int *plen);

int ubx_retval(void);
void ubx_buffer(unsigned char **pbuf, int *plen);

int ubx_check_ack(int cls, int id);

#endif
