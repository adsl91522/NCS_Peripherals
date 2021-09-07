#ifndef LIS2DW12_H_
#define LIS2DW12_H_

#include <drivers/gpio.h>
#include "lis2dw12_reg.h"

enum
{
    LIS2DW12_OK = 0,
    LIS2DW12_FAIL,
};

/* shift value for power mode */
#define LIS2DW12_SHIFT_PM1 4
#define LIS2DW12_SHIFT_PMOTHER 2

/* set interrupt trigger mode */
typedef enum {
  	TRIGGER_SINGLE_TAP,
	TRIGGER_DOUBLE_TAP,
	TRIGGER_FREE_FALL,
	TRIGGER_6D_ORIENTATE,
} lis2dw12_trigger_t;

/* set trigger sensitivity */
typedef enum {
  	OFF,
	LOW,
	MEDIUM,
	HIGH,
} trigger_level_t;


struct lis2dw12_device_config {
	const char *bus_name;
	uint16_t i2c_slave_addr;
	lis2dw12_mode_t pm;
	const char *int_gpio_name;
	uint8_t int_gpio_pin;
};

struct lis2dw12_data {
	const struct device *bus;
	uint16_t reg_addr;
	stmdev_ctx_t *ctx;
};

int lis2dw12_all_int_status_get(uint8_t *status);
int lis2dw12_trigger(lis2dw12_trigger_t trigger_type, trigger_level_t level);
int lis2dw12_read_acceleration(int16_t *buf);
int lis2dw12_read_tilt_angle(float *x_angle, float *y_angle, float *z_angle);

#endif /* LIS2DW12_H_ */
