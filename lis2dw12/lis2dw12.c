#include <string.h>
#include <sys/byteorder.h>
#include <drivers/i2c.h>
#include <logging/log.h>

#include "lis2dw12.h"

#define DT_DRV_COMPAT st_lis2dw12

static const struct device *lis2dw12;

LOG_MODULE_REGISTER(LIS2DW12, CONFIG_SENSOR_LOG_LEVEL);

static int lis2dw12_i2c_read(struct lis2dw12_data *data, uint8_t reg_addr,
				 uint8_t *value, uint16_t len)
{
	return i2c_burst_read(data->bus, data->reg_addr,
			      reg_addr, value, len);
}

static int lis2dw12_i2c_write(struct lis2dw12_data *data, uint8_t reg_addr,
				  uint8_t *value, uint16_t len)
{
	return i2c_burst_write(data->bus, data->reg_addr,
			       reg_addr, value, len);
}

stmdev_ctx_t lis2dw12_i2c_ctx = {
	.read_reg = (stmdev_read_ptr) lis2dw12_i2c_read,
	.write_reg = (stmdev_write_ptr) lis2dw12_i2c_write,
};

int lis2dw12_read_tilt_angle(float *x_angle, float *y_angle, float *z_angle)
{
	int16_t buf[3];
	// float pi = 3.141592653589793;
	// float angleXZ_cal = 0;
	// float angleYZ_cal = 0;
	// float angleXY_cal = 0;
	// float x_cal = 0;
	// float y_cal = 0;
	// float z_cal = 0; 
	// // Calibration
	// float offset_x, offset_y, offset_z, gain_x, gain_y, gain_z;
	// float x_max = 0.365068;
	// float x_min = -0.139763;
	// float y_max = 0.362633;
	// float y_min = -0.135713;
	// float z_max = 0.33633;
	// float z_min = -0.163589;
	// float one_G = 1000 / 4;

	// offset_x = -one_G * (x_max + x_min)/(x_max - x_min);
	// offset_y = -one_G * (y_max + y_min)/(y_max - y_min);
	// offset_z = -one_G * (z_max + z_min)/(z_max - z_min);
	// gain_x = (one_G - offset_x) / x_max;
	// gain_y = (one_G - offset_y) / y_max;
	// gain_z = (one_G - offset_z) / z_max;

	lis2dw12_read_acceleration(buf);

	// x_cal += (int16_t)buf[0] * gain_x + offset_x;
	// y_cal += (int16_t)buf[1] * gain_y + offset_y;
    // z_cal += (int16_t)buf[2] * gain_z + offset_z;

	// angleXZ_cal = atan2(x_cal, z_cal) * 180 / pi;
	// angleYZ_cal = atan2(y_cal, z_cal) * 180 / pi;
	// angleXY_cal = atan2(x_cal, y_cal) * 180 / pi;

	*x_angle = buf[0] / 10;
	*y_angle = buf[1] / 10;
	*z_angle = buf[2] / 10;
    
	return LIS2DW12_OK;
}

int lis2dw12_read_acceleration(int16_t *buf)
{
	struct lis2dw12_data *data = lis2dw12->data;
	const struct lis2dw12_device_config *cfg = lis2dw12->config;
	uint8_t shift;
	int16_t n_buf[3];

	/* fetch raw data sample */
	if (lis2dw12_acceleration_raw_get(data->ctx, n_buf) < 0) {
		LOG_ERR("lis2dw12_acceleration_raw_get fail");
		return LIS2DW12_FAIL;
	}

	/* adjust to resolution */
	if (cfg->pm == LIS2DW12_CONT_LOW_PWR_12bit) {
		shift = LIS2DW12_SHIFT_PM1;
	} else {
		shift = LIS2DW12_SHIFT_PMOTHER;
	}

	buf[0] = sys_le16_to_cpu(n_buf[0]) >> shift;
	buf[1] = sys_le16_to_cpu(n_buf[1]) >> shift;
	buf[2] = sys_le16_to_cpu(n_buf[2]) >> shift;
	// LOG_INF("x %d, y %d, z %d", buf[0], buf[1], buf[2]);
	return LIS2DW12_OK;
}

int lis2dw12_all_int_status_get(uint8_t *status)
{
	struct lis2dw12_data *data = lis2dw12->data;
	if (lis2dw12_read_reg(data->ctx, LIS2DW12_ALL_INT_SRC, status, 1) != LIS2DW12_OK) {
		LOG_ERR("lis2dw12_all_int_status_get fail");
		return LIS2DW12_FAIL;
	}
	
	return LIS2DW12_OK;
}

int lis2dw12_trigger(lis2dw12_trigger_t trigger_type, trigger_level_t level)
{
	struct lis2dw12_data *data = lis2dw12->data;
    lis2dw12_reg_t int_route;
	bool en = 0;
	uint8_t level_tap = 0;	
	uint8_t level_freefall = 0;	
	uint8_t level_6d = 0;	
	
	// int_route.ctrl4_int1_pad_ctrl.int1_drdy = 0;
    // int_route.ctrl4_int1_pad_ctrl.int1_fth = 0;
    // int_route.ctrl4_int1_pad_ctrl.int1_diff5 = 0;
    // int_route.ctrl4_int1_pad_ctrl.int1_tap = 0;
    // int_route.ctrl4_int1_pad_ctrl.int1_ff = 0;
    // int_route.ctrl4_int1_pad_ctrl.int1_wu = 0;
    // int_route.ctrl4_int1_pad_ctrl.int1_single_tap = 0;
    // int_route.ctrl4_int1_pad_ctrl.int1_6d = 0;

	if (lis2dw12_pin_int1_route_get(data->ctx, &int_route.ctrl4_int1_pad_ctrl) != LIS2DW12_OK) {
		LOG_ERR("lis2dw12_pin_int1_route_set fail");
		return LIS2DW12_FAIL;
	}
	/* 
		level_tap: 0~31, ±2 g on x,y,z direction
	*/
	switch(level){
		case OFF:
			en = false;
			break;
		case HIGH:
			en = true;
			level_tap = 5;
			level_freefall = LIS2DW12_FF_TSH_7LSb_FS2g;
			level_6d = 3;
			break;
		case MEDIUM:
			en = true;
			level_tap = 10;
			level_freefall = LIS2DW12_FF_TSH_11LSb_FS2g;
			level_6d = 2;
			break;
		case LOW:
			en = true;
			level_tap = 15;
			level_freefall = LIS2DW12_FF_TSH_15LSb_FS2g;
			level_6d = 1;
			break;
		default:
			break;
	}

	switch(trigger_type){
		case TRIGGER_SINGLE_TAP:
		case TRIGGER_DOUBLE_TAP:
    		if (lis2dw12_tap_threshold_x_set(data->ctx, level_tap) != LIS2DW12_OK) {
				LOG_ERR("lis2dw12_tap_threshold_x_set fail");
				return LIS2DW12_FAIL;
			}

    		if (lis2dw12_tap_threshold_y_set(data->ctx, level_tap) != LIS2DW12_OK) {
				LOG_ERR("lis2dw12_tap_threshold_y_set fail");
				return LIS2DW12_FAIL;
			}

    		if (lis2dw12_tap_threshold_z_set(data->ctx, level_tap) != LIS2DW12_OK) {
				LOG_ERR("lis2dw12_tap_threshold_z_set fail");
				return LIS2DW12_FAIL;
			}

    		if (lis2dw12_tap_detection_on_x_set(data->ctx, en) != LIS2DW12_OK) {
				LOG_ERR("lis2dw12_tap_detection_on_x_set fail");
				return LIS2DW12_FAIL;
			}

    		if (lis2dw12_tap_detection_on_y_set(data->ctx, en) != LIS2DW12_OK) {
				LOG_ERR("lis2dw12_tap_detection_on_y_set fail");
				return LIS2DW12_FAIL;
			}

    		if (lis2dw12_tap_detection_on_z_set(data->ctx, en) != LIS2DW12_OK) {
				LOG_ERR("lis2dw12_tap_detection_on_z_set fail");
				return LIS2DW12_FAIL;
			}	

			if(trigger_type == TRIGGER_SINGLE_TAP){
				int_route.ctrl4_int1_pad_ctrl.int1_single_tap = en;

				if (lis2dw12_tap_mode_set(data->ctx, LIS2DW12_ONLY_SINGLE) != LIS2DW12_OK) {
					LOG_ERR("lis2dw12_tap_mode_set fail");
					return LIS2DW12_FAIL;
				}
				
			}else if(trigger_type == TRIGGER_DOUBLE_TAP){
				int_route.ctrl4_int1_pad_ctrl.int1_tap = en;

				if (lis2dw12_tap_mode_set(data->ctx, LIS2DW12_BOTH_SINGLE_DOUBLE) != LIS2DW12_OK) {
					LOG_ERR("lis2dw12_tap_mode_set fail");
					return LIS2DW12_FAIL;
				}

				if (lis2dw12_tap_shock_set(data->ctx, 0) != LIS2DW12_OK) {
					LOG_ERR("lis2dw12_tap_shock_set fail");
					return LIS2DW12_FAIL;
				}

				if (lis2dw12_tap_dur_set(data->ctx, 0) != LIS2DW12_OK) {
					LOG_ERR("lis2dw12_tap_dur_set fail");
					return LIS2DW12_FAIL;
				}

				if (lis2dw12_tap_quiet_set(data->ctx, 0) != LIS2DW12_OK) {
					LOG_ERR("lis2dw12_tap_quiet_set fail");
					return LIS2DW12_FAIL;
				}
			}
			break;
		case TRIGGER_FREE_FALL:
			int_route.ctrl4_int1_pad_ctrl.int1_ff = en;

			// 1 LSB = 1 * 1/ODR, LSB:0~31
			if (lis2dw12_ff_dur_set(data->ctx, 0) != LIS2DW12_OK) {
				LOG_ERR("lis2dw12_ff_dur_set fail");
				return LIS2DW12_FAIL;
			}

			if (lis2dw12_ff_threshold_set(data->ctx, level_freefall) != LIS2DW12_OK) {
				LOG_ERR("lis2dw12_ff_threshold_set fail");
				return LIS2DW12_FAIL;
			}
			break;
		case TRIGGER_6D_ORIENTATE:
			int_route.ctrl4_int1_pad_ctrl.int1_6d = en;

			// // 4D detection portrait/landscape position enable.
			// if (lis2dw12_4d_mode_set(data->ctx, 1) != LIS2DW12_OK) {
			// 	LOG_ERR("lis2dw12_4d_mode_set fail");
			// 	return LIS2DW12_FAIL;
			// }

			/* 6D_THS[1:0] | Threshold decoding (degrees)
				   00      |       6 (80 degrees)  
				   01      |	   11 (70 degrees) 
				   10      |	   16 (60 degrees) 
				   11      |	   21 (50 degrees) 
			*/
			if (lis2dw12_6d_threshold_set(data->ctx, level_6d) != LIS2DW12_OK) {
				LOG_ERR("lis2dw12_6d_threshold_set fail");
				return LIS2DW12_FAIL;
			}

			if (lis2dw12_6d_feed_data_set(data->ctx, LIS2DW12_ODR_DIV_2_FEED) != LIS2DW12_OK) {
				LOG_ERR("lis2dw12_6d_feed_data_set fail");
				return LIS2DW12_FAIL;
			}
			break;
		default:
			break;
	}
    
    if (lis2dw12_pin_int1_route_set(data->ctx, &int_route.ctrl4_int1_pad_ctrl) != LIS2DW12_OK) {
		LOG_ERR("lis2dw12_pin_int1_route_set fail");
		return LIS2DW12_FAIL;
	}

	return LIS2DW12_OK;
}

static int lis2dw12_init(const struct device *dev)
{
	struct lis2dw12_data *data;
	const struct lis2dw12_device_config *cfg;
	uint8_t chip_id;

	lis2dw12 = dev;
	data = lis2dw12->data;
	cfg = lis2dw12->config;

	data->bus = device_get_binding(cfg->bus_name);
	if (data->bus == NULL) {
		LOG_ERR("master bus not found: %s", cfg->bus_name);
		return LIS2DW12_FAIL;
	}

	data->reg_addr = cfg->i2c_slave_addr;
	data->ctx = &lis2dw12_i2c_ctx;
	data->ctx->handle = data;

	/* check chip ID */
	if (lis2dw12_device_id_get(data->ctx, &chip_id) < 0) {
		LOG_ERR("invalid chip id");
		return LIS2DW12_FAIL;
	}

	/* reset device */
	if (lis2dw12_reset_set(data->ctx, PROPERTY_ENABLE) < 0) {
		LOG_ERR("lis2dw12_reset_set fail");
		return LIS2DW12_FAIL;
	}

	k_busy_wait(100);

	if (lis2dw12_block_data_update_set(data->ctx, PROPERTY_ENABLE) < 0) {
		LOG_ERR("lis2dw12_block_data_update_set fail");
		return LIS2DW12_FAIL;
	}

	/* set power mode */
	if (lis2dw12_write_reg(data->ctx, LIS2DW12_CTRL1, LIS2DW12_CONT_LOW_PWR_12bit, 1)) {
		LOG_ERR("lis2dw12_write_reg CTRL1 fail");
		return LIS2DW12_FAIL;
	}

	/* set default odr and full scale for acc */
	if (lis2dw12_data_rate_set(data->ctx, LIS2DW12_XL_ODR_25Hz) < 0) {
		LOG_ERR("lis2dw12_data_rate_set fail");
		return LIS2DW12_FAIL;
	}

	if (lis2dw12_full_scale_set(data->ctx, LIS2DW12_2g) < 0) {
		LOG_ERR("lis2dw12_full_scale_set fail");
		return LIS2DW12_FAIL;
	}

	if (lis2dw12_act_mode_set(data->ctx, LIS2DW12_NO_DETECTION) < 0) {
		LOG_ERR("lis2dw12_act_mode_set fail");
		return LIS2DW12_FAIL;
	}

	if (lis2dw12_int_notification_set(data->ctx, LIS2DW12_INT_LATCHED) < 0) {
		LOG_ERR("lis2dw12_int_notification_set fail");
		return LIS2DW12_FAIL;
	}

	if (lis2dw12_pin_polarity_set(data->ctx, LIS2DW12_ACTIVE_LOW) < 0) {
		LOG_ERR("lis2dw12_pin_polarity_set fail");
		return LIS2DW12_FAIL;
	}

	if (lis2dw12_power_mode_set(data->ctx, LIS2DW12_CONT_LOW_PWR_4) < 0) {
		LOG_ERR("lis2dw12_power_mode_set fail");
		return LIS2DW12_FAIL;
	}

	// if (lis2dw12_wkup_feed_data_set(data->ctx, LIS2DW12_HP_FEED) < 0) {
	// 	LOG_ERR("lis2dw12_wkup_feed_data_set fail");
	// 	return LIS2DW12_FAIL;
	// }	

	// if (lis2dw12_wkup_dur_set(data->ctx, 5) < 0) {
	// 	LOG_ERR("lis2dw12_wkup_dur_set fail");
	// 	return LIS2DW12_FAIL;
	// }

	// if (lis2dw12_wkup_threshold_set(data->ctx, 10) < 0) {
	// 	LOG_ERR("lis2dw12_wkup_threshold_set fail");
	// 	return LIS2DW12_FAIL;
	// }

	return LIS2DW12_OK;
}

const struct lis2dw12_device_config lis2dw12_cfg = {
	.bus_name = DT_INST_BUS_LABEL(0),
	.i2c_slave_addr = DT_INST_REG_ADDR(0),
	.pm = LIS2DW12_CONT_LOW_PWR_12bit,
	.int_gpio_name = DT_INST_GPIO_LABEL(0, irq_gpios),
	.int_gpio_pin = DT_INST_GPIO_PIN(0, irq_gpios),
};

struct lis2dw12_data lis2dw12_data;

DEVICE_DT_INST_DEFINE(0, lis2dw12_init, device_pm_control_nop,
	     &lis2dw12_data, &lis2dw12_cfg, POST_KERNEL,
	     CONFIG_SENSOR_INIT_PRIORITY, NULL);