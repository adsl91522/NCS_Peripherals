#include <zephyr.h>
#include <drivers/i2c.h>
#include <logging/log.h>

#include <tmd2755.h>

enum {
    TMD2755_OK = 0,
    TMD2755_ERROR = -1,
};

#define TMD2755_ADDRESS                 0x39
#define ENABLE                          0x80
#define ATIME                           0x81
#define PRATE                           0x82
#define AWTIME                          0x83
#define AILTL                           0x84
#define AILTH                           0x85
#define AIHTL                           0x86
#define AIHTH                           0x87
#define PILTL                           0x88
#define PILTH                           0x89
#define PIHTL                           0x8A
#define PIHTH                           0x8B
#define PERS                            0x8C
#define CFG0                            0x8D
#define PCFG0                           0x8E
#define PCFG1                           0x8F
#define PCFG2                           0x90
#define CFG1                            0x91
#define REVID                           0x92
#define ID                              0x93
#define STATUS                          0x94
#define ALSL                            0x95
#define ALSH                            0x96
#define IRL                             0x97
#define IRH                             0x98
#define PDATAL                          0x99
#define PDATAH                          0x9A
#define REVID2                          0xA6
#define SOFTRST                         0xA8
#define PWTIME                          0xA9
#define CFG8                            0xAA
#define CFG3                            0xAB
#define CFG6                            0xAE
#define POFFSETL                        0xC0
#define POFFSETH                        0xC1
#define CALIB                           0xD7
#define CALIB_OFFSET                    0xD8
#define CALIBCFG                        0xD9
#define CALIBSTAT                       0xDC
#define INTENAB                         0xDD
#define FAC_L                           0xE6
#define FAC_H                           0xE7
#define TEST9                           0xF9

const struct device *tmd2755_i2c;

LOG_MODULE_REGISTER(tmd2755, LOG_LEVEL_WRN);

int tmd2755_enable(uint8_t en_flag)
{ 
    if(i2c_reg_write_byte(tmd2755_i2c, TMD2755_ADDRESS, ENABLE, en_flag) != 0){
        LOG_WRN("I2c tmd2755_enable write fail\r\n");
        return TMD2755_ERROR;
    }
    return TMD2755_OK;
}

int tmd2755_atime(uint8_t value)
{
    if(i2c_reg_write_byte(tmd2755_i2c, TMD2755_ADDRESS, ATIME, value) != 0){
        LOG_WRN("I2c tmd2755_atime write fail\r\n");
        return TMD2755_ERROR;
    }
    return TMD2755_OK;
}

int tmd2755_prate(uint8_t value)
{
    if(i2c_reg_write_byte(tmd2755_i2c, TMD2755_ADDRESS, PRATE, value) != 0){
        LOG_WRN("I2c tmd2755_prate write fail\r\n");
        return TMD2755_ERROR;
    }
    return TMD2755_OK;
}

int tmd2755_awtime(uint8_t value)
{
    if(i2c_reg_write_byte(tmd2755_i2c, TMD2755_ADDRESS, AWTIME, value) != 0){
        LOG_WRN("I2c tmd2755_awtime write fail\r\n");
        return TMD2755_ERROR;
    }
    return TMD2755_OK; 
}

int tmd2755_als_threshold(uint16_t aiht, uint16_t ailt)
{
    if(i2c_reg_write_byte(tmd2755_i2c, TMD2755_ADDRESS, AILTL, ailt&0xFF) != 0){
        LOG_WRN("I2c tmd2755_als_threshold write fail\r\n");
        return TMD2755_ERROR;
    }

    if(i2c_reg_write_byte(tmd2755_i2c, TMD2755_ADDRESS, AILTH, (ailt>>8)&0xFF) != 0){
        LOG_WRN("I2c tmd2755_als_threshold write fail\r\n");
        return TMD2755_ERROR;
    }

    if(i2c_reg_write_byte(tmd2755_i2c, TMD2755_ADDRESS, AIHTL, aiht&0xFF) != 0){
        LOG_WRN("I2c tmd2755_als_threshold write fail\r\n");
        return TMD2755_ERROR;
    }

    if(i2c_reg_write_byte(tmd2755_i2c, TMD2755_ADDRESS, AIHTH, (aiht>>8)&0xFF) != 0){
        LOG_WRN("I2c tmd2755_als_threshold write fail\r\n");
        return TMD2755_ERROR;
    }

    return TMD2755_OK;
}

int tmd2755_prox_threshold(uint16_t piht, uint16_t pilt)
{
    if(i2c_reg_write_byte(tmd2755_i2c, TMD2755_ADDRESS, PILTL, pilt&0xFF) != 0){
        LOG_WRN("I2c tmd2755_prox_threshold write fail\r\n");
        return TMD2755_ERROR;
    }

    if(i2c_reg_write_byte(tmd2755_i2c, TMD2755_ADDRESS, PILTH, (pilt>>8)&0x3F) != 0){
        LOG_WRN("I2c tmd2755_prox_threshold write fail\r\n");
        return TMD2755_ERROR;
    }

    if(i2c_reg_write_byte(tmd2755_i2c, TMD2755_ADDRESS, PIHTL, piht&0xFF) != 0){
        LOG_WRN("I2c tmd2755_prox_threshold write fail\r\n");
        return TMD2755_ERROR;
    }

    if(i2c_reg_write_byte(tmd2755_i2c, TMD2755_ADDRESS, PIHTH, (piht>>8)&0x3F) != 0){
        LOG_WRN("I2c tmd2755_prox_threshold write fail\r\n");
        return TMD2755_ERROR;
    }

    return TMD2755_OK;
}

int tmd2755_pers(uint8_t ppers, uint8_t apers)
{
    if(i2c_reg_write_byte(tmd2755_i2c, TMD2755_ADDRESS, PERS, ((ppers<<4)+apers)&0xFF) != 0){
        LOG_WRN("I2c tmd2755_pers write fail\r\n");
        return TMD2755_ERROR;
    }

    return TMD2755_OK;
}

int tmd2755_cfg0(uint8_t cfg0_flag)
{   
    cfg0_flag |= 0x50;    // Reserved default
    if(i2c_reg_write_byte(tmd2755_i2c, TMD2755_ADDRESS, CFG0, cfg0_flag) != 0){
        LOG_WRN("I2c tmd2755_cfg0 write fail\r\n");
        return TMD2755_ERROR;
    }
    return TMD2755_OK;
}

int tmd2755_pcfg0(uint8_t pgain1, uint8_t ppulse)
{
    if(i2c_reg_write_byte(tmd2755_i2c, TMD2755_ADDRESS, PCFG0, (pgain1+(ppulse-1))&0xFF) != 0){
        LOG_WRN("I2c tmd2755_pcfg0 write fail\r\n");
        return TMD2755_ERROR;
    }

    return TMD2755_OK;
}

int tmd2755_pcfg1(uint16_t ppulse_len, uint8_t pldrive)
{ 
    uint8_t temp = (ppulse_len-2)&0xFF;
    if(i2c_reg_write_byte(tmd2755_i2c, TMD2755_ADDRESS, PCFG2, temp) != 0){
        LOG_WRN("I2c tmd2755_pcfg1 write fail\r\n");
        return TMD2755_ERROR;
    }

    temp = (((ppulse_len-2)>>2)&0xC0)+pldrive+0x30;   // 0x30 = Reserved default
    if(i2c_reg_write_byte(tmd2755_i2c, TMD2755_ADDRESS, PCFG1, temp) != 0){
        LOG_WRN("I2c tmd2755_pcfg1 write fail\r\n");
        return TMD2755_ERROR;
    }

    return TMD2755_OK;   
}

int tmd2755_cfg1(uint8_t pgain2, uint8_t again)
{
    if(i2c_reg_write_byte(tmd2755_i2c, TMD2755_ADDRESS, CFG1, (again | pgain2)&0xFF) != 0){
        LOG_WRN("I2c tmd2755_cfg1 write fail\r\n");
        return TMD2755_ERROR;
    }

    return TMD2755_OK;
}

int tmd2755_revid(uint8_t *buf)
{
    if(i2c_reg_read_byte(tmd2755_i2c, TMD2755_ADDRESS, REVID, buf) != 0){
        LOG_WRN("I2c tmd2755_revid read fail\r\n");
        return TMD2755_ERROR;
    }

    return TMD2755_OK;
}

int tmd2755_id(uint8_t *buf)
{
    if(i2c_reg_read_byte(tmd2755_i2c, TMD2755_ADDRESS, ID, buf) != 0){
        LOG_WRN("I2c tmd2755_id read fail\r\n");
        return TMD2755_ERROR;
    }

    return TMD2755_OK;
}

int tmd2755_status_reg(uint8_t *buf)
{
    if(i2c_reg_read_byte(tmd2755_i2c, TMD2755_ADDRESS, STATUS, buf) != 0){
        LOG_WRN("I2c tmd2755_status_reg read fail\r\n");
        return TMD2755_ERROR;
    }

    return TMD2755_OK;
}

int tmd2755_als_data(uint16_t *buf)
{
    if(i2c_reg_read_byte(tmd2755_i2c, TMD2755_ADDRESS, ALSH, (uint8_t *)buf) != 0){
        LOG_WRN("I2c tmd2755_als_data read fail\r\n");
        return TMD2755_ERROR;
    }

    *buf<<=8;

    if(i2c_reg_read_byte(tmd2755_i2c, TMD2755_ADDRESS, ALSL, (uint8_t *)buf) != 0){
        LOG_WRN("I2c tmd2755_als_data read fail\r\n");
        return TMD2755_ERROR;
    }

    return TMD2755_OK;
}

int tmd2755_ir_data(uint16_t *buf)
{
    if(i2c_reg_read_byte(tmd2755_i2c, TMD2755_ADDRESS, IRH, (uint8_t *)buf) != 0){
        LOG_WRN("I2c tmd2755_ir_data read fail\r\n");
        return TMD2755_ERROR;
    }

    *buf<<=8;

    if(i2c_reg_read_byte(tmd2755_i2c, TMD2755_ADDRESS, IRL, (uint8_t *)buf) != 0){
        LOG_WRN("I2c tmd2755_ir_data read fail\r\n");
        return TMD2755_ERROR;
    }

    return TMD2755_OK;
}

int tmd2755_pdata(uint16_t *buf)
{
    if(i2c_reg_read_byte(tmd2755_i2c, TMD2755_ADDRESS, PDATAH, (uint8_t *)buf) != 0){
        LOG_WRN("I2c tmd2755_pdata read fail\r\n");
        return TMD2755_ERROR;
    }

    *buf<<=8;

    if(i2c_reg_read_byte(tmd2755_i2c, TMD2755_ADDRESS, PDATAL, (uint8_t *)buf) != 0){
        LOG_WRN("I2c tmd2755_pdata read fail\r\n");
        return TMD2755_ERROR;
    }

    return TMD2755_OK;
}

int tmd2755_revid2(uint8_t *buf)
{
    if(i2c_reg_read_byte(tmd2755_i2c, TMD2755_ADDRESS, REVID2, buf) != 0){
        LOG_WRN("I2c tmd2755_revid2 read fail\r\n");
        return TMD2755_ERROR;
    }

    return TMD2755_OK;
}

int tmd2755_soft_reset(uint8_t sr_flag)
{
    if(i2c_reg_write_byte(tmd2755_i2c, TMD2755_ADDRESS, SOFTRST, sr_flag) != 0){
        LOG_WRN("I2c tmd2755_soft_reset write fail\r\n");
        return TMD2755_ERROR;
    }
    return TMD2755_OK;
}

int tmd2755_pwtime(uint8_t value)
{
    if(i2c_reg_write_byte(tmd2755_i2c, TMD2755_ADDRESS, PWTIME, value) != 0){
        LOG_WRN("I2c tmd2755_pwtime write fail\r\n");
        return TMD2755_ERROR;
    }
    return TMD2755_OK; 
}

/*  Reserved  */
int tmd2755_cfg8(void)
{
    if(i2c_reg_write_byte(tmd2755_i2c, TMD2755_ADDRESS, CFG8, 0x29) != 0){
        LOG_WRN("I2c tmd2755_cfg8 write fail\r\n");
        return TMD2755_ERROR;
    }
    return TMD2755_OK;
}

int tmd2755_cfg3(uint8_t cfg3_flag)
{
    if(i2c_reg_write_byte(tmd2755_i2c, TMD2755_ADDRESS, CFG3, cfg3_flag | 0x01) != 0){
        LOG_WRN("I2c tmd2755_cfg3 write fail\r\n");
        return TMD2755_ERROR;
    }
    return TMD2755_OK;
}

int tmd2755_cfg6(uint8_t cfg6_flag)
{
    if(i2c_reg_write_byte(tmd2755_i2c, TMD2755_ADDRESS, CFG6, cfg6_flag | 0x3F) != 0){
        LOG_WRN("I2c tmd2755_cfg6 write fail\r\n");
        return TMD2755_ERROR;
    }
    return TMD2755_OK;
}

int tmd2755_poffset(int poffset)
{
    if(poffset < 0){
        poffset+=255;
    }else{
        poffset+=256;
    }
    if(i2c_reg_write_byte(tmd2755_i2c, TMD2755_ADDRESS, POFFSETH, (poffset>>8)&0xFF) != 0){
        LOG_WRN("I2c tmd2755_poffset write fail\r\n");
        return TMD2755_ERROR;
    }

    if(i2c_reg_write_byte(tmd2755_i2c, TMD2755_ADDRESS, POFFSETL, poffset&0xFF) != 0){
        LOG_WRN("I2c tmd2755_poffset write fail\r\n");
        return TMD2755_ERROR;
    }
    return TMD2755_OK;
}

int tmd2755_calib(uint8_t calib_flag)
{
    if(i2c_reg_write_byte(tmd2755_i2c, TMD2755_ADDRESS, CALIB, calib_flag) != 0){
        LOG_WRN("I2c tmd2755_calib write fail\r\n");
        return TMD2755_ERROR;
    }
    return TMD2755_OK;
}

int tmd2755_calib_offset(uint8_t en_flag, uint8_t range)
{
    if(i2c_reg_write_byte(tmd2755_i2c, TMD2755_ADDRESS, CALIB_OFFSET, en_flag | range) != 0){
        LOG_WRN("I2c tmd2755_calib_offset write fail\r\n");
        return TMD2755_ERROR;
    }
    return TMD2755_OK;
}

int tmd2755_calib_cfg(uint8_t binsrch_target, uint8_t auto_offset_adj, uint8_t prox_avg)
{
    uint8_t temp = binsrch_target | auto_offset_adj | prox_avg | 0x10;  // 0x10 Reserved
    if(i2c_reg_write_byte(tmd2755_i2c, TMD2755_ADDRESS, CALIBCFG, temp) != 0){
        LOG_WRN("I2c tmd2755_calib_cfg write fail\r\n");
        return TMD2755_ERROR;
    }
    return TMD2755_OK;
}

int tmd2755_calib_stat(uint8_t *buf)
{
    if(i2c_reg_read_byte(tmd2755_i2c, TMD2755_ADDRESS, CALIBSTAT, buf) != 0){
        LOG_WRN("I2c tmd2755_calib_stat read fail\r\n");
        return TMD2755_ERROR;
    }

    return TMD2755_OK;
}

int tmd2755_intenab(uint8_t isr_flag)
{
    if(i2c_reg_write_byte(tmd2755_i2c, TMD2755_ADDRESS, INTENAB, isr_flag) != 0){
        LOG_WRN("I2c tmd2755_intenab write fail\r\n");
        return TMD2755_ERROR;
    }
    return TMD2755_OK;
}

/*  Reserved  */
int tmd2755_factory_data(void)
{
    if(i2c_reg_read_byte(tmd2755_i2c, TMD2755_ADDRESS, FAC_H, 0x00) != 0){
        LOG_WRN("I2c tmd2755_factory_data read fail\r\n");
        return TMD2755_ERROR;
    }

    if(i2c_reg_read_byte(tmd2755_i2c, TMD2755_ADDRESS, FAC_L, 0x00) != 0){
        LOG_WRN("I2c tmd2755_factory_data read fail\r\n");
        return TMD2755_ERROR;
    }

    return TMD2755_OK;
}

/*  Reserved  */
int tmd2755_test9(void)
{
    if(i2c_reg_write_byte(tmd2755_i2c, TMD2755_ADDRESS, TEST9, 0x02) != 0){
        LOG_WRN("I2c tmd2755_test9 write fail\r\n");
        return TMD2755_ERROR;
    }
    return TMD2755_OK;
}

void tmd2755_i2c_init(const struct device *i2c)
{
    tmd2755_i2c = i2c;
}
