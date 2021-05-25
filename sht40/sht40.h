#ifndef _sht40_h_
#define _sht40_h_

#include <drivers/i2c.h>

enum {
    SHT_OK = 0,
    SHT_ERROR = -1,
};

#define	T_RH_HIGH_PREC                0xFD
#define T_RH_MID_PREC                 0xF6
#define T_RH_LOW_PREC                 0xE0
#define HIGH_HEATER_POWER_1S          0x39			//200mW @ 3.3V for 1s
#define HIGH_HEATER_POWER_01S         0x32			//200mW @ 3.3V for 0.1s
#define MID_HEATER_POWER_1S           0x2F			//110mW @ 3.3V for 1s
#define MID_HEATER_POWER_01S          0x24			//110mW @ 3.3V for 01s
#define LOW_HEATER_POWER_1S           0x1E			//20mW @ 3.3V for 1s
#define LOW_HEATER_POWER_01S          0x15			//20mW @ 3.3V for 0.1s

int sht40_read_temp_humi(float *temperature, float *humidity, uint8_t prec_level);
int sht40_set_heater(float *temperature, float *humidity, uint8_t heater_level);
int sht40_read_serial(uint8_t *buf);
int sht40_soft_reset(void);
void sht40_i2c_init(const struct device *i2c);

#endif