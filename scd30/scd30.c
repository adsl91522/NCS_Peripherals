/*
 * Browan Communications Inc.
 *
 * Sensirion SCD30: CO2, humidity and temperature sensor
 */
#include "scd30.h"
#include "sensirion_common.h"

#include <drivers/i2c.h>
#include <logging/log.h>

#define DT_DRV_COMPAT sensirion_scd30

#define SCD30_CMD_START_PERIODIC_MEASUREMENT 0x0010
#define SCD30_CMD_STOP_PERIODIC_MEASUREMENT 0x0104
#define SCD30_CMD_READ_MEASUREMENT 0x0300
#define SCD30_CMD_SET_MEASUREMENT_INTERVAL 0x4600
#define SCD30_CMD_GET_DATA_READY 0x0202
#define SCD30_CMD_SET_TEMPERATURE_OFFSET 0x5403
#define SCD30_CMD_SET_ALTITUDE 0x5102
#define SCD30_CMD_SET_FORCED_RECALIBRATION 0x5204
#define SCD30_CMD_AUTO_SELF_CALIBRATION 0x5306
#define SCD30_CMD_READ_FW_VER 0xD100
#define SCD30_CMD_SOFT_RESET 0xD304
#define SCD30_WRITE_DELAY_US 20000

LOG_MODULE_REGISTER(SCD30, CONFIG_SENSOR_LOG_LEVEL);

static const struct device *i2c = NULL;
static uint8_t i2c_addr;
static uint8_t i2c_speed;

int scd30_init(void)
{
    // i2c init
    char *bus_name = DT_INST_BUS_LABEL(0);
    uint32_t i2c_cfg;
    i2c = device_get_binding(bus_name);
    if (!i2c)
    {
        LOG_ERR("i2c bus not found: %s", bus_name);
        return SCD30_FAIL;
    }
    i2c_addr = DT_INST_REG_ADDR(0);
    i2c_speed = I2C_SPEED_STANDARD;
    i2c_cfg = I2C_MODE_MASTER | I2C_SPEED_SET(i2c_speed);
    i2c_configure(i2c, i2c_cfg);
    LOG_DBG("i2c bus %s found, i2c addr: 0x%02X, i2c speed: %d",
            bus_name, i2c_addr, i2c_speed);

    // check fw version
    int16_t error;
    uint16_t fw_ver;
    error = sensirion_i2c_read_cmd(i2c, i2c_addr, SCD30_CMD_READ_FW_VER,
                                   &fw_ver, SENSIRION_NUM_WORDS(fw_ver));
    if (error != NO_ERROR)
    {
        LOG_DBG("sensirion_i2c_read_cmd fail (%d)", error);
        return SCD30_FAIL;
    }
    LOG_DBG("fw version: %02X.%02X", (uint8_t)(fw_ver >> 8), (uint8_t)(fw_ver & 0xFF));
    return SCD30_OK;
}

int scd30_set_measurement_interval(uint16_t interval_sec)
{
    if (i2c == NULL)
    {
        LOG_ERR("i2c bus has not been initialized");
        return SCD30_FAIL;
    }

    if (interval_sec < 2 || interval_sec > 1800)
    {
        LOG_ERR("out of allowable range");
        return SCD30_FAIL;
    }

    int error = sensirion_i2c_write_cmd_with_args(i2c, i2c_addr,
                                                  SCD30_CMD_SET_MEASUREMENT_INTERVAL,
                                                  &interval_sec,
                                                  SENSIRION_NUM_WORDS(interval_sec));
    if (error != NO_ERROR)
    {
        LOG_ERR("sensirion_i2c_write_cmd_with_args error (%d)", error);
        return SCD30_FAIL;
    }
    sensirion_sleep_usec(SCD30_WRITE_DELAY_US);
    return SCD30_OK;
}

int scd30_start_periodic_measurement(uint16_t ambient_pressure_mbar)
{
    if (ambient_pressure_mbar &&
        (ambient_pressure_mbar < 700 || ambient_pressure_mbar > 1400))
    {
        LOG_ERR("out of allowable range");
        return SCD30_FAIL;
    }

    int error = sensirion_i2c_write_cmd_with_args(i2c, i2c_addr,
                                                  SCD30_CMD_START_PERIODIC_MEASUREMENT,
                                                  &ambient_pressure_mbar,
                                                  SENSIRION_NUM_WORDS(ambient_pressure_mbar));
    if (error != NO_ERROR)
    {
        LOG_ERR("sensirion_i2c_write_cmd_with_args error (%d)", error);
        return SCD30_FAIL;
    }
    return SCD30_OK;
}

int scd30_stop_periodic_measurement(void)
{
    int error = sensirion_i2c_write_cmd(i2c, i2c_addr,
                                        SCD30_CMD_STOP_PERIODIC_MEASUREMENT);
    if (error != NO_ERROR)
    {
        LOG_ERR("sensirion_i2c_write_cmd error (%d)", error);
        return SCD30_FAIL;
    }
    return SCD30_OK;
}

int scd30_get_data_ready(uint16_t *data_ready)
{
    int error = sensirion_i2c_delayed_read_cmd(i2c, i2c_addr,
                                               SCD30_CMD_GET_DATA_READY,
                                               3000,
                                               data_ready,
                                               SENSIRION_NUM_WORDS(*data_ready));
    if (error != NO_ERROR)
    {
        LOG_ERR("sensirion_i2c_delayed_read_cmd error (%d)", error);
        return SCD30_FAIL;
    }
    return SCD30_OK;
}

int scd30_read_measurement(float *co2_ppm,
                           float *temperature,
                           float *humidity)
{
    int error;
    uint8_t data[3][4];

    error = sensirion_i2c_write_cmd(i2c, i2c_addr, SCD30_CMD_READ_MEASUREMENT);
    if (error != NO_ERROR)
    {
        LOG_ERR("sensirion_i2c_write_cmd error (%d)", error);
        return SCD30_FAIL;
    }

    error = sensirion_i2c_read_words_as_bytes(i2c, i2c_addr,
                                              &data[0][0],
                                              SENSIRION_NUM_WORDS(data));
    if (error != NO_ERROR)
    {
        LOG_ERR("sensirion_i2c_read_words_as_bytes error (%d)", error);
        return SCD30_FAIL;
    }

    *co2_ppm = sensirion_bytes_to_float(data[0]);
    *temperature = sensirion_bytes_to_float(data[1]);
    *humidity = sensirion_bytes_to_float(data[2]);
    return SCD30_OK;
}
