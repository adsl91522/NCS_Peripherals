/*
 * Browan Communications Inc.
 *
 * gnss functions.
 */
#include <zephyr.h>
#include <device.h>
#include <drivers/gpio.h>
#include <drivers/led.h>
#include <drivers/sensor.h>
#include <drivers/uart.h>
#include <console/console.h>
#include <console/tty.h>
#include <logging/log.h>
#include <sys/util.h>

#include <stdio.h>

#include "bitstream.h"
#include "gnss2.h"
#include "serial.h"

static void startup(void);
static void engine(void);
static void config(void);
static void startup_timer_func(struct k_timer *timer_id);
static void engine_timer_func(struct k_timer *timer_id);
static void config_timer_func(struct k_timer *timer_id);
static void cfg_ack_wait(void);
static void rxdone(void);

K_TIMER_DEFINE(startup_timer, startup_timer_func, NULL);
K_TIMER_DEFINE(engine_timer, engine_timer_func, NULL);
K_TIMER_DEFINE(config_timer, config_timer_func, NULL);

LOG_MODULE_REGISTER(gnss2, LOG_LEVEL_INF);

static struct k_delayed_work gnss_on_work;
static struct k_delayed_work gnss_startup_work;

static void startup_timer_func(struct k_timer *timer_id)
{
    startup();
    return;
}

static void engine_timer_func(struct k_timer *timer_id)
{
    engine();
    return;
}

static void config_timer_func(struct k_timer *timer_id)
{
    config();
    return;
}

const struct device *gpio00;
const struct device *gpio01;

static struct
{
    unsigned int startup;
    unsigned int flags;
    gnss_cb cb;
    gnss_tp tp;

    struct
    {
        unsigned int actual;
        unsigned int target;
    } config;

    struct
    {
        unsigned char cls;
        unsigned char id;
        osjobcb_t cb;
    } cfg;

#ifdef TABS_CC
    s64_t t_on;
#endif

#ifdef GNSS_EXT_API
    const void *ec_buf;
    unsigned int ec_n;
#endif

#ifdef GNSS_AID
#ifndef GNSS_AID_CT
#define GNSS_AID_CT 4
#endif
#define GNSS_AID_SZ UBX_MSG_SZ(68)
    struct
    {
        // time aiding
        struct
        {
            int week;   // week number (- done; 0 none; + set)
            int tow;    // time of week
            int32_t ts; // corresponding os_time
        } time;
        // position aiding
        struct
        {
            int32_t lat; // latitude    [1e-7 deg]
            int32_t lon; // longitude   [1e-7 deg]
            int32_t alt; // altitude    [cm]
            int32_t acc; // accuracy    [cm] (- done; 0 none; + set)
        } pos;
        // space vehicle aiding
        struct
        {
            uint32_t have; // set of SVs we have
            uint32_t done; // set of SVs we done
            int next;      // index of next slot in data ring buffer
            unsigned char data[GNSS_AID_CT][GNSS_AID_SZ];
        } ephem;
    } aid;
#endif

#ifndef GNSS_BUFSZ
#define GNSS_BUFSZ 1536
#endif
    unsigned char buf[GNSS_BUFSZ];
} state;

// flags
enum
{
    F_SHUTDOWN = (1 << 0),
};

// proprietary message callback
static void cb_propmsg(int cls, int id)
{
    if (state.cb)
    {
        ubx_msg msg = {
            .cls = cls,
            .id = id,
        };
        state.cb(&msg);
    }
}

#ifdef GNSS_AID

static void aid_next(void);
static void aid_next_timer_func(struct k_timer *timer_id);

K_TIMER_DEFINE(aid_next_timer, aid_next_timer_func, NULL);

static void aid_next_timer_func(struct k_timer *timer_id)
{
    aid_next();
    return;
}

#define AID_SV_BIT(sv) (1 << ((sv)-1))

#define GNSS_AID_SAT_PACKED_SZ 412

// clear all aiding data
static void aid_clear(void)
{
    // clear time
    state.aid.time.week = 0;
    // clear position
    state.aid.pos.acc = 0;
    // clear ephemerides
    for (int i = 0; i < GNSS_AID_CT; i++)
    {
        state.aid.ephem.data[i][6 + 2] = 0; // SVID 0 is invalid
    }
    state.aid.ephem.have = 0;
    state.aid.ephem.done = 0;
    state.aid.ephem.next = 0;
}

// add aiding data for time
void gnss_aid_time(int week, int tow, int32_t ts)
{
    // only process if we haven't yet
    if (state.aid.time.week < 0)
    {
        return;
    }
    state.aid.time.week = week;
    state.aid.time.tow = tow;
    state.aid.time.ts = ts;
}

// add aiding data for position
void gnss_aid_pos(int lat, int lon, int alt, int acc)
{
    // only process if we haven't yet
    if (state.aid.pos.acc < 0)
    {
        return;
    }
    state.aid.pos.lat = lat;
    state.aid.pos.lon = lon;
    state.aid.pos.alt = alt;
    state.aid.pos.acc = acc;
}

// add aiding data for a space vehicle
void gnss_aid_add_ephem(unsigned char *src)
{
    unsigned int sv = src[6 + 2];

    // only process if we don't already have it or done it
    if (((state.aid.ephem.have | state.aid.ephem.done) & AID_SV_BIT(sv)) == 0)
    {
        // if we are overwriting valid data, remove from set
        unsigned int oldsv = state.aid.ephem.data[state.aid.ephem.next][6 + 2];
        if (oldsv != 0)
        {
            state.aid.ephem.have &= ~AID_SV_BIT(oldsv);
        }
        // store new data, add to set
        memcpy(state.aid.ephem.data[state.aid.ephem.next], src, GNSS_AID_SZ);
        state.aid.ephem.have |= AID_SV_BIT(sv);
        // update next slot
        state.aid.ephem.next += 1;
        if (state.aid.ephem.next == GNSS_AID_CT)
        {
            state.aid.ephem.next = 0;
        }
    }
}

void process_aiding_beacon(unsigned char *buf, int len)
{
        bitstream bs;
        bits_init(&bs, buf, len);
        // Note: The bitstream module is buffer safe, i.e. bits_*get() methods will
        // not overrun the input buffer. If an attempt is made to read beyond the
        // end of the input stream, zeros are substituted for the missing bits.
        aid_clear();

        int week = bits_uget(&bs, 10) + 1957; // GPS week
        int tow = bits_uget(&bs, 20);         // GPS time-of-week
        //aid_time(week, tow);
        gnss_aid_time(week, tow, 0);

        int lat = bits_sget(&bs, 18) * 10000;       // (1e-7 deg)
        int lon = bits_sget(&bs, 19) * 10000;       // (1e-7 deg)
        int alt = (bits_uget(&bs, 13) - 500) * 100; // (cm)
        int acc = (bits_uget(&bs, 4) + 1) * 50000;  // (cm)
        //aid_pos(lat, lon, alt, acc);
        gnss_aid_pos(lat, lon, alt, acc);

        LOG_INF("GPS aiding beacon (%.3s %02d:%02d:%02d)",
               "SunMonTueWedThuFriSat" + tow / 86400 % 7 * 3, tow / 3600 % 24, tow / 60 % 60, tow % 60);

        uint32_t tox0 = (tow >> 4) + bits_sget(&bs, 10); // toX base

        while (bits_left(&bs) >= GNSS_AID_SAT_PACKED_SZ)
        {
            unsigned char msg[8 + 68], *p = msg;
            // create UBX-MGA-GPS_EPH message payload
            ubx_hdr(&p, UBX_MGA_GPS, 68);
            ubx_u1(&p, 0x01);                            // type (EPH)
            ubx_u1(&p, 0x00);                            // version
            ubx_u1(&p, bits_uget(&bs, 5) + 1);           // svid
            ubx_u1(&p, 0);                               // reserved
            ubx_u1(&p, bits_uget(&bs, 1));               // fit interval
            ubx_u1(&p, bits_uget(&bs, 4));               // ura index
            ubx_u1(&p, bits_uget(&bs, 8));               // sv health
            ubx_u1(&p, bits_sget(&bs, 8));               // tgd (signed)
            ubx_u2(&p, bits_uget(&bs, 10));              // iodc
            uint32_t toctoe = tox0 + bits_uget(&bs, 2);  // toc/toe (based on tox0)
            ubx_u2(&p, toctoe);                          // toc
            ubx_u1(&p, 0);                               // reserved
            ubx_u1(&p, bits_sget(&bs, 8));               // af2 (signed)
            ubx_u2(&p, bits_sget(&bs, 16));              // af1 (signed)
            ubx_u4(&p, bits_sget(&bs, 22));              // af0 (signed)
            ubx_u2(&p, bits_sget(&bs, 16));              // crs (signed)
            ubx_u2(&p, bits_sget(&bs, 16));              // deltaN (signed)
            ubx_u4(&p, bits_sget(&bs, 32));              // m0 (signed)
            ubx_u2(&p, bits_sget(&bs, 16));              // cuc (signed)
            ubx_u2(&p, bits_sget(&bs, 16));              // cus (signed)
            ubx_u4(&p, bits_uget(&bs, 32));              // e
            ubx_u4(&p, bits_sget(&bs, 18) + 2701991341); // sqrtA
            ubx_u2(&p, toctoe);                          // toe
            ubx_u2(&p, bits_sget(&bs, 16));              // cic (signed)
            ubx_u4(&p, bits_sget(&bs, 32));              // omega0 (signed)
            ubx_u2(&p, bits_sget(&bs, 16));              // cis (signed)
            ubx_u2(&p, bits_sget(&bs, 16));              // crc (signed)
            ubx_u4(&p, bits_sget(&bs, 32));              // i0 (signed)
            ubx_u4(&p, bits_sget(&bs, 32));              // omega (signed)
            ubx_u4(&p, bits_sget(&bs, 24));              // omegaDot (signed)
            ubx_u2(&p, bits_sget(&bs, 14));              // idot (signed)
            ubx_u2(&p, 0);                               // reserved
            ubx_add_crc(msg, 68);
            gnss_aid_add_ephem(msg);
            //i++;
            // msg buffer now contains complete uBlox protocol message
        }
}

// provide next aiding data to GNSS, if any
static bool do_aid(void)
{
    // time aiding
    if (state.aid.time.week > 0)
    {
        //LOG_INF("do_aid state.aid.time.week=%d",state.aid.time.week);
        // calculate time delta
        //ostime_t dt = os_getTime() - state.aid.time.ts;
        //int ds = osticks2sec(dt);
        //int dn = 1000 * osticks2us(dt - sec2osticks(ds));
        int ds = 0;
        int dn = 0;
        // prepare MGA-INI-TIME[GNSS]
        memset(state.buf, 0, sizeof(state.buf));
        unsigned char *p = state.buf;
        ubx_hdr(&p, UBX_MGA_INI, 24);
        ubx_u1(&p, 0x11);                    // type
        ubx_u1(&p, 0x00);                    // version
        ubx_u1(&p, 0);                       // reference none (on receipt of message)
        ubx_u1(&p, 0);                       // gnssId GPS time
        ubx_u2(&p, 0);                       // reserved
        ubx_u2(&p, state.aid.time.week);     // week number
        ubx_u4(&p, state.aid.time.tow + ds); // time of week
        ubx_u4(&p, dn);                      // time of week nanoseconds
        ubx_u2(&p, 1);                       // accuracy seconds
        ubx_u2(&p, 0);                       // reserved
        ubx_u4(&p, 0);                       // accuracy nanoseconds
        ubx_add_crc(state.buf, 24);
        serial_tx(state.buf, 8 + 24, aid_next);
        state.aid.time.week = -1;
        goto aiding;
    }
    else if (state.aid.time.week == 0)
    {
        return false; // no time? no aiding!
    }

    // location
    if (state.aid.pos.acc > 0)
    {
        //LOG_INF("do_aid state.aid.pos.acc=%d",state.aid.pos.acc);
        // prepare MGA-INI-POS[LLH]
        memset(state.buf, 0, sizeof(state.buf));
        unsigned char *p = state.buf;
        ubx_hdr(&p, UBX_MGA_INI, 20);
        ubx_u1(&p, 0x01);              // type
        ubx_u1(&p, 0x00);              // version
        ubx_u2(&p, 0);                 // reserved
        ubx_u4(&p, state.aid.pos.lat); // latitude  (1e-7 deg)
        ubx_u4(&p, state.aid.pos.lon); // longitude (1e-7 deg)
        ubx_u4(&p, state.aid.pos.alt); // altitude (cm)
        ubx_u4(&p, state.aid.pos.acc); // position accuracy (cm)
        ubx_add_crc(state.buf, 20);
        serial_tx(state.buf, 8 + 20, aid_next);
        state.aid.pos.acc = -1;
        goto aiding;
    }

    // ephemerides
    uint32_t mask = state.aid.ephem.have & ~state.aid.ephem.done;
    int i = state.aid.ephem.next;
    do
    {
        i = (i == 0) ? (GNSS_AID_CT - 1) : (i - 1);
        unsigned int sv = state.aid.ephem.data[i][6 + 2];
        if (sv && (mask & AID_SV_BIT(sv)))
        {
            state.aid.ephem.done |= AID_SV_BIT(sv);
            if(state.aid.ephem.data[i]!=NULL)
            {
                serial_tx(state.aid.ephem.data[i], GNSS_AID_SZ, aid_next);
            }
            else
            {
                LOG_INF("######ephem serial_tx else ########");
            }
            goto aiding;
        }
    } while (i != state.aid.ephem.next);
    return false;

aiding:
    cb_propmsg(GNSS_MSG_WTX);
    return true;
}

static void aid_next(void)
{
    if (do_aid() == false)
    {
        //k_timer_start(&engine_timer, K_MSEC(3), K_MSEC(0));
        //k_timer_start(&engine_timer, K_NO_WAIT, K_NO_WAIT);
        engine();
    }
}

#endif

// startup sequence
enum
{
    S_OFF,           // GNSS is off (initial state)
    S_POWER_READY,   // power ramp up done
    S_CFG_PORT_DONE, // port configuration done
    S_CFG_ANT_DONE,  // antenna configuration done
    S_CFG_PM2_DONE,  // power management configuration done
    S_RUNNING,       // GNSS is ready and running
};

static void rxdone(void)
{
    unsigned int n = serial_rx_count();
    unsigned char *buf = state.buf;
    unsigned char *end = buf + n;
    ubx_msg msg;

    while (ubx_parse(&buf, end, &msg) == UBX_OK)
    {
        if (state.cb)
        {
            state.cb(&msg);
        }
    }
    k_timer_start(&engine_timer, K_MSEC(1), K_MSEC(0));
    //engine();
}

static void cfg_ack_wait(void)
{
    unsigned int n = serial_rx_count();
    unsigned char *buf = state.buf;
    unsigned char *end = buf + n;
    ubx_msg msg;

    if (ubx_parse(&buf, end, &msg) == UBX_OK)
    {
        if (msg.cls == UBX_ACK)
        {
            LOG_INF("config %02X-%02X: %s", msg.payload[0], msg.payload[1],
                   (msg.id == 1) ? "OK" : "failed");
            if (msg.payload[0] != state.cfg.cls || msg.payload[1] != state.cfg.id)
            {
                LOG_INF("  ! cls/id mismatch, expected: %02X-%02X, actual: %02X-%02X",
                       state.cfg.cls, state.cfg.id, msg.payload[0], msg.payload[1]);
            }
            goto done;
        }
    }
    LOG_INF("config %02X-%02X: no ACK/NAK received", state.cfg.cls, state.cfg.id);
done:
    cb_propmsg(GNSS_MSG_WTX);
    state.cfg.cb();
}

static void cfg_do(const void *buf, unsigned int len, osjobcb_t cb)
{
    const unsigned char *cbuf = buf;
    state.cfg.cls = cbuf[2];
    state.cfg.id = cbuf[3];
    state.cfg.cb = cb;
    serial_tx_rx(buf, len, state.buf, sizeof(state.buf), 100, 1200, cfg_ack_wait);
}

static void cfg_msgrate(unsigned char *buf, unsigned int cls, unsigned int id, unsigned int rate)
{
    unsigned char *ptr = buf;
    ubx_hdr(&ptr, UBX_CFG_MSG, 3); //p.184
    ubx_u1(&ptr, cls);
    ubx_u1(&ptr, id);
    ubx_u1(&ptr, rate);
    ubx_add_crc(buf, 3);
}

static void cfg_rxm(unsigned char *buf, unsigned int psm)
{
    unsigned char *ptr = buf;
    ubx_hdr(&ptr, UBX_CFG_RXM, 2); //p.226
    ubx_u1(&ptr, 0);               // reserved1
    ubx_u1(&ptr, psm ? 1 : 0);
    ubx_add_crc(buf, 2);
}

static void cfg_gnss_block(unsigned char **p, int max_chan, unsigned int cfg)
{
    ubx_u1(p, 4);               // res tracker channels
    ubx_u1(p, max_chan);        // max tracker channels
    ubx_u1(p, 0);               // reserved
    ubx_u4(p, (cfg << 16) | 1); // flags (cfg, enable)
}

static void cfg_gnss(unsigned char *buf, unsigned int mask)
{
    unsigned char *ptr = buf;
    ubx_hdr(&ptr, UBX_CFG_GNSS, 4 + 7 * 8); //p.176
    ubx_u1(&ptr, 0);                        // version
    ubx_u1(&ptr, 0xff);                     // num tracking channels (ro)
    ubx_u1(&ptr, 0xff);                     // num tracking channels (wr) - use all
    ubx_u1(&ptr, 7);                        // num blocks to follow
    for (int i = 0; i < 7; i++)
    {
        ubx_u1(&ptr, i); // GNSS id
        if (i == UBX_GNSS_GPS && (mask & GNSS_CFG_GPS))
        {
            cfg_gnss_block(&ptr, 32, 1); // L1C/A
        }
        else if ((i == UBX_GNSS_GALILEO) && (mask & GNSS_CFG_GALILEO))
        {
            cfg_gnss_block(&ptr, 30, 1); // E1OS
        }
        else if ((i == UBX_GNSS_BEIDOU) && (mask & GNSS_CFG_BEIDOU))
        {
            cfg_gnss_block(&ptr, 30, 1); // B1I
        }
        else if ((i == UBX_GNSS_GLONASS) && (mask & GNSS_CFG_GLONASS))
        {
            cfg_gnss_block(&ptr, 24, 1); // L1OF
        }
        else
        {
            // disable all others
            memset(ptr, 0, 7);
            ptr += 7;
        }
    }
    ubx_add_crc(buf, 4 + 7 * 8);
}

#define GNSS_CFG_GNSS_MASK (GNSS_CFG_GPS | GNSS_CFG_GLONASS | GNSS_CFG_BEIDOU | GNSS_CFG_GALILEO)

static void config(void)
{
    static unsigned char cfgbuf[8 + 60];
    unsigned int d = state.config.actual ^ state.config.target;

    if (d & GNSS_CFG_MSG_NAVPVT)
    { // 8+3
        cfg_msgrate(cfgbuf, UBX_NAV_PVT, (state.config.target & GNSS_CFG_MSG_NAVPVT) ? 1 : 0);
        state.config.actual = (state.config.actual & ~GNSS_CFG_MSG_NAVPVT) | (state.config.target & GNSS_CFG_MSG_NAVPVT);
        cfg_do(cfgbuf, 8 + 3, config);
    }
    else if (d & GNSS_CFG_MSG_NAVSAT)
    { // 8+3
        cfg_msgrate(cfgbuf, UBX_NAV_SAT, (state.config.target & GNSS_CFG_MSG_NAVSAT) ? 1 : 0);
        state.config.actual = (state.config.actual & ~GNSS_CFG_MSG_NAVSAT) | (state.config.target & GNSS_CFG_MSG_NAVSAT);
        cfg_do(cfgbuf, 8 + 3, config);
    }
    else if (d & GNSS_CFG_MSG_MONHW)
    { // 8+3
        cfg_msgrate(cfgbuf, UBX_MON_HW, (state.config.target & GNSS_CFG_MSG_MONHW) ? 1 : 0);
        state.config.actual = (state.config.actual & ~GNSS_CFG_MSG_MONHW) | (state.config.target & GNSS_CFG_MSG_MONHW);
        cfg_do(cfgbuf, 8 + 3, config);
    }
    else if (d & GNSS_CFG_PSM)
    { // 8+2
        cfg_rxm(cfgbuf, (state.config.target & GNSS_CFG_PSM));
        state.config.actual = (state.config.actual & ~GNSS_CFG_PSM) | (state.config.target & GNSS_CFG_PSM);
        cfg_do(cfgbuf, 8 + 2, config);
    }
    else if (d & GNSS_CFG_GNSS_MASK)
    { // 8+60
        cfg_gnss(cfgbuf, state.config.target);
        state.config.actual = (state.config.actual & ~GNSS_CFG_GNSS_MASK) | (state.config.target & GNSS_CFG_GNSS_MASK);
        cfg_do(cfgbuf, 8 + 60, config);
    }
    else
    {
        //ASSERT(d == 0);
        LOG_INF("config done");
        //k_timer_start(&engine_timer, K_MSEC(1), K_MSEC(0));
        engine();
    }
}

static void engine(void)
{
    //ASSERT(state.startup == S_RUNNING);
    if (state.flags & F_SHUTDOWN)
    {
        LOG_INF("gnss: shutdown");
        // turn GPS off
        gpio_pin_set(gpio00, 28, 0);

        state.startup = S_OFF;
        cb_propmsg(GNSS_MSG_OFF);
        return;
    }

    if (state.config.actual != state.config.target)
    {
        LOG_INF("config update");
        //k_timer_start(&config_timer, K_MSEC(1), K_MSEC(0));
        config();
#ifdef GNSS_AID
    }
    else if (do_aid())
    {
        LOG_INF("aiding...");
#endif
    }
    else
    {
        serial_rx(state.buf, sizeof(state.buf), 100, 1200, rxdone);
    }
}

static void startup(void)
{
    switch (state.startup)
    {
    case S_OFF:
        LOG_INF("gnss: startup");
        aid_clear();
        //gpio_pin_configure(gpio00, 28, GPIO_OUTPUT_HIGH);
        //state.startup += 1;
    case S_POWER_READY:
        cfg_do(
            // >>> UBlox.cdef('CFG-PRT', {'portID':1, 'inProtoMask':{'inUbx':True}, 'outProtoMask':{'outUbx': True}})
            "\xb5\x62\x06\x00\x14\x00\x01\x00\x00\x00\xc0\x08\x00\x00\x80\x25\x00\x00\x01\x00\x01\x00\x00\x00\x00\x00\x8a\x79",
            28, startup);
        break;
    case S_CFG_PORT_DONE:
        // configure antenna switch
        cfg_do(
            // --> EVA-M8 Hardware Integration Manual, page 17
            "\xb5\x62\x06\x41\x0c\x00\x00\x00\x03\x1f\x90\x47\x4f\xb1\xff\xff\xea\xff\x33\x98",
            20, startup);
        break;
    case S_CFG_ANT_DONE:
        // configure power management
        cfg_do(
            // >>> UBlox.cdef('CFG-PM2', {'flags':{'mode':'PSMCT', 'doNotEnterOff':True}, 'updatePeriod':1000, 'onTime':30})
            "\xb5\x62\x06\x3b\x30\x00\x02\x00\x00\x00\x00\x00\x03\x00\xe8\x03\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x1e\x00"
            "\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x7f\x34",
            56, startup);
        break;
    case S_CFG_PM2_DONE:
        // start the engine
        state.config.actual = 0;
        //k_timer_start(&engine_timer, K_MSEC(1), K_MSEC(0));
        engine();
        break;

    default:
        //ASSERT(0);
        LOG_ERR("ASSERT(0)");
    }
    state.startup += 1;
}

static void gnss_on_work_function(struct k_work *item)
{
    //LOG_INF("gnss_on_work_function");
    gpio_pin_configure(gpio00, 28, GPIO_OUTPUT_HIGH);
    return;
}

static void gnss_startup_work_function(struct k_work *item)
{
    //LOG_INF("gnss_startup_work_function");
    startup();
    return;
}

void gnss_init(void)
{
    usart_init();
    gpio00 = device_get_binding(DT_LABEL(DT_NODELABEL(gpio0)));
    gpio01 = device_get_binding(DT_LABEL(DT_NODELABEL(gpio1)));
    k_delayed_work_init(&gnss_on_work, gnss_on_work_function);
    k_delayed_work_init(&gnss_startup_work, gnss_startup_work_function);
}

void gnss_config(unsigned int set, unsigned int clear)
{
    state.config.target = (state.config.target & ~clear) | set;
}

void gnss_setCallback(gnss_cb cb)
{
    state.cb = cb;
}

void gnss_vbackup(bool on)
{
    if (on)
    {
        gpio_pin_configure(gpio01, 1, GPIO_OUTPUT | GPIO_PUSH_PULL);
        gpio_pin_set(gpio01, 1, 1);
    }
    else
    {
        gpio_pin_configure(gpio01, 1, GPIO_OUTPUT | GPIO_OPEN_DRAIN);
    }
}

void gnss_power(bool on)
{
    if (on)
    {
        state.flags &= ~F_SHUTDOWN;
        //LOG_INF("gnss_power state.startup=%d",state.startup);
        if (state.startup == S_OFF)
        {
            state_task_k_delayed_work_submit(&gnss_on_work, K_MSEC(1));
            state_task_k_delayed_work_submit(&gnss_startup_work, K_MSEC(3));
        }
    }
    else
    {
        state.flags |= F_SHUTDOWN;
    }
}
