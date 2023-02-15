#include <zephyr.h>
#include <drivers/i2c.h>
#include <logging/log.h>

#include <sht40.h>

#define I2C_ADDR                      0x44
#define	T_RH_HIGH_PREC                0xFD
#define T_RH_MID_PREC                 0xF6
#define T_RH_LOW_PREC                 0xE0
#define READ_SERIAL                   0x89
#define SOFT_RESET                    0x94

const struct device *sht40_i2c;

static uint8_t tx_buf[10] = {0};
static uint8_t rx_buf[10] = {0};

#define NRF_LOG_FLOAT_MARKER "%s%d.%01d"
#define NRF_LOG_FLOAT(val)  (uint32_t)(((val)<0 && (val)>-1.0) ? "-":""), \
                            (int32_t)(val),                              \
                            (int32_t)((((val) >0 )? (val)-(int32_t)(val)   \
                                                            :(int32_t)(val) - (val))*100)

LOG_MODULE_REGISTER(sht40, LOG_LEVEL_WRN);
// LOG_MODULE_REGISTER(sht40, LOG_LEVEL_INF);


int sht40_read_temp_humi(float *temperature, float *humidity, uint8_t prec_level)
{
    tx_buf[0] = prec_level;
    if(i2c_write(sht40_i2c, tx_buf, 1, I2C_ADDR) != 0){
        LOG_WRN("I2c sht40_read_temp_humi write fail");
        return SHT_ERROR;
    }

    k_msleep(10);

    if(i2c_read(sht40_i2c, rx_buf, 6, I2C_ADDR) != 0){
        LOG_WRN("I2c sht40_read_temp_humi read fail");
        return SHT_ERROR;
    }
    /* c temperature calculate */
    *temperature = (((rx_buf[0] * 256 + rx_buf[1]) * 175) / 65535.0) - 45;
    /* f temperature calculate */
    // buf[1] = buf[0] * 1.8 + 32;
    /* humidity calculate */
    *humidity = (((rx_buf[3] * 256 + rx_buf[4]) * 125) / 65535.0) - 6;
    // LOG_INF("Temp:" NRF_LOG_FLOAT_MARKER " °C",NRF_LOG_FLOAT(*temperature));

    return SHT_OK;
}

int sht40_set_heater(float *temperature, float *humidity, uint8_t heater_level)
{
    tx_buf[0] = heater_level;
    if(i2c_write(sht40_i2c, tx_buf, 1, I2C_ADDR) != 0){
        LOG_WRN("I2c sht40_set_heater write fail\r\n");
        return SHT_ERROR;
    }

    k_msleep(1100);

    if(i2c_read(sht40_i2c, rx_buf, 6, I2C_ADDR) != 0){
        LOG_WRN("I2c sht40_read_temp_humi read fail");
        return SHT_ERROR;
    }
    /* c temperature calculate */
    *temperature = (((rx_buf[0] * 256 + rx_buf[1]) * 175) / 65535.0) - 45;
    /* f temperature calculate */
    // buf[1] = buf[0] * 1.8 + 32;
    /* humidity calculate */
    *humidity = (((rx_buf[3] * 256 + rx_buf[4]) * 125) / 65535.0) - 6;
    return SHT_OK;
}

int sht40_read_serial(uint8_t *buf)
{
    tx_buf[0] = READ_SERIAL;
    if(i2c_write(sht40_i2c, tx_buf, 1, I2C_ADDR) != 0){
        LOG_WRN("I2c sht40_read_serial write fail\r\n");
        return SHT_ERROR;
    }

    k_msleep(10);

    if(i2c_read(sht40_i2c, rx_buf, 6, I2C_ADDR) != 0){
        LOG_WRN("I2c sht40_read_temp_humi read fail");
        return SHT_ERROR;
    }
     
    for(int i=0; i<6; i++){
       buf[i] = rx_buf[i];
    }

    return SHT_OK;
}

int sht40_soft_reset(void)
{
    tx_buf[0] = SOFT_RESET;
    if(i2c_write(sht40_i2c, tx_buf, 1, I2C_ADDR) != 0){
        LOG_WRN("I2c sht40_soft_reset write fail\r\n");
        return SHT_ERROR;
    }

    k_msleep(10);

    return SHT_OK;
}

void sht40_i2c_init(const struct device *i2c)
{
    sht40_i2c = i2c;
}