/*
 * Browan Communications Inc.
 *
 * gnss functions.
 */
#ifndef _gnss2_h_
#define _gnss2_h_

#include <stdint.h>
#include <stdbool.h>

#include "usart.h"
#include "ublox.h"

#define GNSS_AID 1
typedef struct sFUNCallback
{
    void (*FunCallback)(void);
} FUNCallback_t;

void gnss_init(void);
void gnss_vbackup(bool on);
void gnss_power(bool on);

#define GNSS_MSG_OFF 0xFF, 0x00 // proprietary message: GNSS module switched off
#define GNSS_MSG_WTX 0xFF, 0x01 // proprietary message: Wait extension

typedef void (*gnss_cb)(ubx_msg *msg);
void gnss_setCallback(gnss_cb cb);

typedef void (*gnss_tp)(void);
void gnss_setTimepulse(gnss_tp tp);

#ifdef GNSS_AID
void gnss_aid_add_ephem(unsigned char *src);
void gnss_aid_time(int week, int tow, ostime_t ts);
void gnss_aid_pos(int lat, int lon, int alt, int acc); // units: 1e-7 dec / cm
void process_aiding_beacon(unsigned char *buf, int len);
#endif

enum
{
    GNSS_CFG_MSG_NAVPVT = (1 << 0),
    GNSS_CFG_MSG_NAVSAT = (1 << 1),
    GNSS_CFG_MSG_MONHW = (1 << 2),

    GNSS_CFG_PSM = (1 << 3),

    GNSS_CFG_GPS = (1 << 4),
    GNSS_CFG_GLONASS = (1 << 5),
    GNSS_CFG_BEIDOU = (1 << 6),
    GNSS_CFG_GALILEO = (1 << 7),
};

void gnss_config(unsigned int set, unsigned int clear);

#ifdef GNSS_EXT_API
void gnss_ext_cfg(const void *buf, unsigned int n);
#endif

#endif
