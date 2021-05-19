#ifndef _tmd2755_h_
#define _tmd2755_h_

#include <drivers/i2c.h>

/*  Enable bit parameter  */
#define PON                             0x01    // This field activates the internal oscillator
                                                // and ADC channels. Active high.

#define AEN                             0x02    // This bit actives the ALS function. Active high.

#define PEN                             0x04    // This bit activates the proximity detection.
                                                // Active high.

#define AWEN                            0x08    // This bit activates the ALS wait feature which is
                                                // set by the AWTIME register. Active high.

#define PWEN                            0x10    // This bit activates the proximity wait feature
                                                // which is set by the PWTIME register. Active high.

/*  CFG0 bit parameter  */
#define AWLONG                          0x04    // When AWLONG (ALS Wait Long) is asserted the wait
                                                // period as set by AWTIME is increased by a factor of 12.

#define PWLONG                          0x08    // When PWLONG (PROX Wait Long) is asserted the wait
                                                // period as set by PWTIME is increased by a factor of 12.

/*  PGAIN1 parameter  */
#define PGAIN1_1X                       0x00
#define PGAIN1_2X                       0x40
#define PGAIN1_4X                       0x80
#define PGAIN1_8X                       0xC0

/*  PLDRIVE bit parameter  */
#define PL_7MA                          0x05
#define PL_8MA                          0x06
#define PL_9MA                          0x07
#define PL_10MA                         0x08

/*  PGAIN2 bit parameter  */
#define STAGE2_2_5x                     0x00
#define STAGE2_5x                       0x20
#define STAGE2_10x                      0x60

/*  AGAIN bit parameter  */
#define ALS_128x                        0x08
#define ALS_1024x                       0x0B

/*  SOFTRST bit parameter  */
#define SRST                            0x01    // Writing a 1 to this bit will cause all registers to be reset
                                                // to their default state. This will immediately terminate all
                                                // device operation and put the device into the sleep state.

#define POR                             0x02    // Writing a 1 to this bit will cause a power on reset.
                                                // This will immediately terminate all device operation
                                                // and put the device into the sleep state.

/*  CFG3 bit parameter  */
#define SAI                             0x10    // The Sleep After Interrupt bit is used to place the device into
                                                // a low power mode upon an interrupt pin assertion.

#define INT_READ_CLEAR                  0x80    // If set, then flag bits in the STATUS register will be reset
                                                // whenever the STATUS register is read over I2C.

/*  CFG6 bit parameter  */
#define APC_DISABLE                     0x40   // Proximity automatic pulse control (APC) disable.

/*  CALIB bit parameter  */
#define START_OFFSET_CAL                0x01    // Set to 1 to start a calibration sequence.

#define CALPRATE                        0x10    // Enables PRATE during calibration. Useful when averaging is enabled.

#define ELECTRICAL_CALIBRATION          0x20    // Selects proximity calibration type.
                                                // 0 = Electrical and optical crosstalk.
                                                // 1 = Electrical crosstalk only.

#define CALAVG                          0x80    // Enables proximity hardware averaging as selected with PROX_AVG during calibration.


/*  CALIB_OFFSET bit parameter  */
#define EN_RANGE_EXTENSION              0x20    // Setting this bit to a 1 enables the proximity offset range extension functionality.
                                                // See the OFFSET_RANGE_EXTENSION bits.

/*  PROX_AVG   */
#define DIS_PROX_AVG                    0x00    // PROX_AVG defines the number of ADC samples collected and hardware averaged during
                                                // a proximity cycle.
#define PROX_AVG_2                      0x01
#define PROX_AVG_4                      0x02
#define PROX_AVG_8                      0x03
#define PROX_AVG_16                     0x04


/*  AUTO_OFFSET_ADJ   */
#define AUTO_OFFSET_ADJ                 0x08    // If set, this bit causes the value in POFFSETL register to be decremented if PDATA
                                                // ever becomes zero.


/*  BINSRCH_TARGET   */
#define PDATA_TARGET_3                  0x00    // Proximity offset calibration result target.
#define PDATA_TARGET_7                  0x20
#define PDATA_TARGET_15                 0x40
#define PDATA_TARGET_31                 0x60
#define PDATA_TARGET_63                 0x80
#define PDATA_TARGET_127                0xA0
#define PDATA_TARGET_255                0xC0
#define PDATA_TARGET_511                0xE0


/*  INTENAB bit parameter  */
#define ZIEN                            0x04    // Zero Detect Interrupt Enable
#define CIEN                            0x08    // Calibration Interrupt Enable
#define AIEN                            0x10    // ALS Interrupt Enable
#define PIEN                            0x20    // Proximity Interrupt Enable
#define PSIEN                           0x40    // Proximity Saturation Interrupt Enable
#define ASIEN                           0x80    // ALS Saturation Interrupt Enable

/**
 * @brief: Enables states and interrupts
 * @param: Follow the Enables bit parameter.
 * @direction: R/W
 * @Reset value: 0x00
 *
 * @retval: 0 is successful
 * @retval: -1 write or read error
 *
 * @note1: Before activating AEN or PEN, preset each applicable operating mode registers and bits.
 * @note2: When the ALS function is enabled (AEN = 1), this bit must be set to a one (PWEN = 1).
 */
int tmd2755_enable(uint8_t en_flag);

/**
 * @brief: ADC integration time
 *
 *  The ATIME value specifies the ALS integration time in 2.78ms intervals
 *
 * @param: value | integration cycles | integreation time | max ALS
 *         0x00  |          1         |       2.78ms      |  1023
 *         0x01  |          2         |       5.56ms      |  2047
 *         0x11  |         18         |         50ms      |  18431
 *         0x23  |         36         |        100ms      |  36863
 *         0x3F  |         64         |        178ms      |  65535
 *         0xFF  |        256         |        712ms      |  65535
 *
 * @direction: R/W
 * @Reset value: 0x00
 *
 * @retval: 0 is successful
 * @retval: -1 write or read error
 */
int tmd2755_atime(uint8_t value);

/**
 * @brief: Proximity time
 * @param: This register defines the duration of 1 Prox Sample, which is (PRATE + 1) * 88�gs.
 * @direction: R/W
 * @Reset value: 0x1F
 *
 * @retval: 0 is successful
 * @retval: -1 is write or read error
 */
int tmd2755_prate(uint8_t value);

/**
 * @brief: ALS wait time
 *
 * Value that specifies the wait time in 2.78ms increments.
 *
 * @param: value | Increments | wait time | AWLONG enable |
 *         0x00  |      1     |   2.78ms  |     33.4ms    |
 *         0x01  |      2     |   5.56ms  |     66.7ms    |
 *         0x11  |     18     |     50ms  |     600ms     |
 *         0x23  |     36     |    100ms  |     1.20s     |
 *         0x3F  |     64     |    178ms  |     2.14s     |
 *         0xFF  |    256     |    712ms  |     8.54s     |
 *
 * @direction: R/W
 * @Reset value: 0x00
 *
 * @retval: 0 is successful
 * @retval: -1 is write or read error
 *
 * @note: The wait timer is implemented using a down counter. Wait time = Increment x 2.78ms.
          If AWLONG is enabled then Wait time = Increment x 2.78ms x 12.
 */
int tmd2755_awtime(uint8_t value);

/**
 * @brief: This register sets the ALS threshold.
 *
 * If the value generated by the ALS channel (CH0) is below the AILTL/H threshold or
 * over the AIHTL/H threshold and the APERS value is reached, the AINT bit is asserted.
 * If AIEN is set, then the INT pin will also assert.
 *
 * @param: The ALS (CH0) channel is compared against high-going 16-bit threshold value set by AIHTL and AIHTH.
 * @param: The ALS (CH0) channel is compared against low-going 16-bit threshold value set by AILTL and AILTH.
 * @direction: R/W
 * @Reset value: 0x00
 *
 * @retval: 0 is successful
 * @retval: -1 is write or read error
 */
int tmd2755_als_threshold(uint16_t aiht, uint16_t ailt);

/**
 * @brief: This register sets the proximity threshold.
 *
 * If the value generated by the proximity channel (CH0) is below the PILTL/H threshold or
 * over the PIHTL/H threshold and the APERS value is reached, the PINT bit is asserted.
 * If PIEN is set, then the INT pin will also assert.
 *
 * @param: The proximity (CH0) channel is compared against high-going 14-bit threshold value set by PIHTL and PIHTH.
 * @param: The proximity (CH0) channel is compared against low-going 14-bit threshold value set by PILTL and PILTH.
 * @direction: R/W
 * @Reset value: 0x00
 *
 * @retval: 0 is successful
 * @retval: -1 is write or read error
 */
int tmd2755_prox_threshold(uint16_t piht, uint16_t pilt);

/**
 * @brief: ALS and proximity interrupt persistence filters.
 *
 * The frequency of consecutive proximity or ALS (CH0) channel results outside of threshold limits are counted;
 * This count value is compared against the PPERS or APERS value.
 * If the counter is equal to the PPERS or APERS value an interrupt is asserted.
 * Any time a proximity channel result is inside the threshold values the counter is cleared.
 *
 * @param: ppers register sets the proximity persistence filter. Parameter range 0 to 15.
 *         value | description
 *          0x00 | Every proximity cycle
 *          0x01 | Any value outside proximity thresholds
 *          0x02 | 2 consecutive proximity values out of range
 *          0x03 | 3 consecutive proximity values out of range
 *          ...  | ...
 *          0x15 | 15 consecutive proximity values out of range
 *
 * @param: apers register sets the ALS persistence filter. Parameter range 0 to 15.
 *         value | description
 *          0x00 | Every ALS cycle
 *          0x01 | Any value outside ALS thresholds
 *          0x02 | 2 consecutive ALS values out of range
 *          0x03 | 3 consecutive ALS values out of range
 *          0x04 | 5 consecutive ALS values out of range
 *          0x05 | 10 consecutive ALS values out of range
 *          0x06 | 15 consecutive ALS values out of range
 *          ...  | ...
 *          0x14 | 55 consecutive ALS values out of range
 *          0x15 | 60 consecutive ALS values out of range
 *
 * @direction: R/W
 * @Reset value: 0x00
 *
 * @retval: 0 is successful
 * @retval: -1 is write or read error
 */
int tmd2755_pers(uint8_t ppers, uint8_t apers);

/**
 * @brief: Configuration zero
 *
 * @param: follow the cfg0 bit parameter
 * @direction: R/W
 * @Reset value: 0x50
 *
 * @retval: 0 is successful
 * @retval: -1 is write or read error
 */
int tmd2755_cfg0(uint8_t cfg0_flag);

/**
 * @brief: Proximity configuration zero.
 *
 * @param: pgain1 field along with the PGAIN2 bits in the CFG1 register, sets the gain of the proximity IR sensor.
 *         follow the PGAIN1 definition parameter.
 * @param: ppulse maximum number of pulses in a single proximity cycle. Parameter range is 1 to 64.
 * @direction: R/W
 * @Reset value: 0x8F
 *
 * @retval: 0 is successful
 * @retval: -1 is write or read error
 */
int tmd2755_pcfg0(uint8_t pgain1, uint8_t ppulse);

/**
 * @brief: Proximity configuration merge one and two.
 *
 * @param: ppulse_len 10-bit Pulse Length control setting, parameter range is 32(us) to 1025(us).
 * @param: pldrive This field sets the drive strength of the IR VCSEL current. Values are approximate;
 *         actual current through the VCSEL is factory trimmed to normalize IR intensity.
 *         Follow the PLDRIVE bit parameter.
 * @direction: R/W
 * @Reset value: PCFG1 0x32, PCFG2 0x20
 *
 * @retval: 0 is successful
 * @retval: -1 is write or read error
 */
int tmd2755_pcfg1(uint16_t ppulse_len, uint8_t pldrive);

/**
 * @brief: Configuration one
 *
 * @param: pgain2 along with the PGAIN1 bits in the PCFG0 register, sets the gain of the proximity IR sensor.
 *         Follow the PGAIN2 bit parameter.
 * @param: again sets the gain of the ALS sensor. Follow the AGAIN bit parameter.
 * @direction: R/W
 * @Reset value: 0x68
 *
 * @retval: 0 is successful
 * @retval: -1 is write or read error
 */
int tmd2755_cfg1(uint8_t pgain2, uint8_t again);

/**
 * @brief: Revision ID, bit 2:0.
 *
 * @param: buf Pointer to storage for read data.
 *
 * @direction: R
 * @Reset value: 0x00
 *
 * @retval: 0 is successful
 * @retval: -1 is write or read error
 */
int tmd2755_revid(uint8_t *buf);

/**
 * @brief: Device ID, bit 7:2.
 *
 * @param: buf Pointer to storage for read data.
 *
 * @direction: R
 * @Reset value: 0x00
 *
 * @retval: 0 is successful
 * @retval: -1 is write or read error
 */
int tmd2755_id(uint8_t *buf);

/**
 * @brief: Device status.
 *
 * bit |     bit name    | bit descript
 *  0  |   PSAT_AMBIENT  | The Ambient Proximity Saturation Interrupt flag signals that the AFE has saturated during the IR VCSEL inactive portion of proximity integration.
 *  1  | PSAT_REFLECTIVE | The Reflective Proximity Saturation Interrupt flag signals that the AFE has saturated during the IR VCSEL active portion of proximity integration.
 *  2  |        ZINT     | Zero detection interrupt flag indicates that a zero value in PDATA has caused the proximity offset to be decremented (if AUTO_OFFSET_ADJ = 1).
 *  3  |        CINT     | Calibration interrupt flag indicates that calibration has completed.
 *  4  |        AINT     | ALS interrupt flag indicates that ALS results (CH0) have exceeded thresholds and persistence settings.
 *  5  |        PINT     | Proximity interrupt flag indicates that proximity results have exceeded thresholds and persistence settings.
 *  6  |        PSAT     | Proximity saturation flag indicates that an ambient-or reflective-saturation event occurred during a previous proximity cycle.
 *  7  |        ASAT     | Analog saturation flag signals that the ALS results may be unreliable due to saturation of the AFE.
 *
 * @param: buf Pointer to storage for read data.
 *
 * @direction: R, SC
 * @Reset value: 0x00
 *
 * @retval: 0 is successful
 * @retval: -1 is write or read error
 *
 * @note: All flags in this register can be cleared by setting the bit high.
          Alternatively, if the INT_READ_CLEAR in the CFG3 register bit is set,
          then simply reading this register automatically clears all eight flags.
 */
int tmd2755_status_reg(uint8_t *buf);

/**
 * @brief: ALS (CH0) data. This register contains the 16-bit ALS channel (CH0) data.
 *
 * @param: buf Pointer to storage for read data.
 *
 * @direction: R
 * @Reset value: 0x00
 *
 * @retval: 0 is successful
 * @retval: -1 is write or read error
 */
int tmd2755_als_data(uint16_t *buf);

/**
 * @brief: ALS (CH1) data. This register contains the 16-bit IR channel (CH1) data.
 *
 * @param: buf Pointer to storage for read data.
 *
 * @direction: R
 * @Reset value: 0x00
 *
 * @retval: 0 is successful
 * @retval: -1 is write or read error
 */
int tmd2755_ir_data(uint16_t *buf);

/**
 * @brief: Proximity ADC data. This register contains the high byte of the 14-bit proximity ADC data when APC is enabled.
 *
 * @param: buf Pointer to storage for read data.
 *
 * @direction: R
 * @Reset value: 0x00
 *
 * @retval: 0 is successful
 * @retval: -1 is write or read error
 *
 * @note: If Automatic Pulse Control (APC) is disabled by setting bit 6 in CFG6 to 1,
 *        then the proximity data converts to a 10-bit value. PDATAL contains the 8 most
 *        significant bits of the 10-bit value and PDATAH bit locations 1:0 contain the
 *        lower 2-bits. When APC is disabled, only the upper 8-bits are compared against
 *        the threshold values contained in PILTL and PIHTL.
 */
int tmd2755_pdata(uint16_t *buf);

/**
 * @brief: Revision ID two, bit 3:0.
 *
 * @param: buf Pointer to storage for read data.
 *
 * @direction: R
 * @Reset value: 0x00
 *
 * @retval: 0 is successful
 * @retval: -1 is write or read error
 */
int tmd2755_revid2(uint8_t *buf);

/**
 * @brief: Soft reset
 *
 * @param: follow the SOFTRST definition parameter
 * @direction: R/W
 * @Reset value: 0x00
 *
 * @retval: 0 is successful
 * @retval: -1 is write or read error
 */
int tmd2755_soft_reset(uint8_t sr_flag);

/**
 * @brief: Proximity wait time
 *
 * Value that specifies the wait time in 2.78ms increments.
 *
 * @param: value | Increments | wait time | PWLONG enable |
 *         0x00  |      1     |   2.78ms  |     33.4ms    |
 *         0x01  |      2     |   5.56ms  |     66.7ms    |
 *         0x11  |     18     |     50ms  |     600ms     |
 *         0x23  |     36     |    100ms  |     1.20s     |
 *         0x3F  |     64     |    178ms  |     2.14s     |
 *         0xFF  |    256     |    712ms  |     8.54s     |
 *
 * @direction: R/W
 * @Reset value: 0x00
 *
 * @retval: 0 is successful
 * @retval: -1 is write or read error
 *
 * @note: The wait timer is implemented using a down counter. Wait time = Increment x 2.78ms.
          If PWLONG is enabled then Wait time = Increment x 2.78ms x 12.
 */
int tmd2755_pwtime(uint8_t value);

/**
 * @brief: Configuration eight, Reserved. Must be set to 0x29.
 *
 * @direction: R/W
 * @Reset value: 0x2A
 *
 * @retval: 0 is successful
 * @retval: -1 is write or read error
 */
int tmd2755_cfg8(void);

/**
 * @brief: Configuration three
 *
 * @param: Follow the CFG3 bit parameter.
 *
 * @direction: R/W
 * @Reset value: 0x01
 *
 * @retval: 0 is successful
 * @retval: -1 is write or read error
 *
 * @note: The SAI bit sets the device operational mode following the completion of an ALS or proximity cycle.
 *        If AINT and AIEN are both set or if PINT and PIEN are both set, causing an interrupt on the INT pin,
 *        and the SAI bit is set, then the oscillator will deactivate. The device will appear as if PON = 0,
 *        however, PON will read as 1. The device can only be reactivated (oscillator enabled) by clearing
 *        the interrupts in the STATUS register.
 */
int tmd2755_cfg3(uint8_t cfg3_flag);

/**
 * @brief: Configuration six
 *
 * @param: Follow the CFG6 bit parameter.
 * @direction: R/W
 * @Reset value: 0x3F
 *
 * @retval: 0 is successful
 * @retval: -1 is write or read error
 */
int tmd2755_cfg6(uint8_t cfg6_flag);

/**
 * @brief: Proximity offset data, This register contains the magnitude portion of proximity offset adjust value.
 *
 * @param: poffset The POFFSET controls shift PDATA to remove crosstalk from the proximity data.
 *         The values range from -255 to 255. This value can be set manually, or it can be set by the Proximity offset calibration.
 *
 * @direction: R/W
 * @Reset value: 0x00
 *
 * @retval: 0 is successful
 * @retval: -1 is write or read error
 *
 * @note: Typically, optical and/or electrical crosstalk negatively influence proximity operation and results.
 *        The POFFSETL/POFFSETH registers provide a mechanism to remove system crosstalk from the proximity data.
 *        POFFSETL and POFFSETH contains the magnitude and sign of a value which adjusts PDATA is generated in the AFE.
 *        An offset value in the range of �� 255 is possible.
 */
int tmd2755_poffset(int poffset);

/**
 * @brief: Proximity offset calibration
 *
 * @param: Follow the CALIB bit parameter.
 * @direction: R/W
 * @Reset value: 0x00
 *
 * @retval: 0 is successful
 * @retval: -1 is write or read error
 *
 * @note: Proximity response in systems with electrical and optical crosstalk may be improved by using the calibration feature.
 *        Optical crosstalk is caused when the photodiode receives a portion of the VCSEL IR which was unintentionally reflected by
 *        a surface other than the target. Electrical offset is caused by electrical disturbance in the sensor AFE, and also influences
 *        the proximity result. The calibration routine adjusts the value in POFFSETL/H until the proximity result is as close to the binary
 *        search target as possible. Optical and electrical calibration function identically, except that during an electrical calibration
 *        the proximity photodiode is disconnected from the AFE. An electrical calibration can be initiated anytime by setting the
 *        ELECTRICAL_CALIBRATION and START_OFFSET_CAL bits. To perform an optical (and electrical) calibration do not set the
 *        ELECTRICAL_CALIBRATION bit when setting the START_OFFSET_CALIB. The CINT flag will assert after calibration has finished. Upon
 *        completion proximity offset registers are automatically loaded with calibration result.
 */
int tmd2755_calib(uint8_t calib_flag);

/**
 * @brief: Proximity offset extension
 *
 * @param: en_flag follow the CALIB_OFFSET bit parameter.
 * @param: range
 *         value |       selection       |
 *           0   |        Nominal        |
 *           1   |    Nominal+1 steps    |
 *           2   |    Nominal+2 steps    |
 *           3   |    Nominal+3 steps    |
 *          ...  | Nominal+(value) steps |
 *           31  |    Nominal+31 steps   |
 *
 * @direction: R/W
 * @Reset value: 0x00
 *
 * @retval: 0 is successful
 * @retval: -1 is write or read error
 *
 * @note: For applications with high optical proximity crosstalk (the emitted IR optical signal appears at the IR sensor), the offset
 *        range can be extended in discrete steps. To determine the best range extension step for the application, a proximity calibration
 *        cycle is initiated and the resulting proximity offset is captured in the POFFSETL/H registers.
 */
int tmd2755_calib_offset(uint8_t en_flag, uint8_t range);

/**
 * @brief: Proximity offset calibration control
 *
 * @param: binsrch_target Proximity offset calibration result target. follow the BINSRCH_TARGET definition parameter
 * @param: auto_offset_adj If set, this bit causes the value in POFFSETL register to be decremented if PDATA ever becomes zero.
 *         Follow the AUTO_OFFSET_ADJ definition parameter
 * @param: prox_avg PROX_AVG defines the number of ADC samples collected and hardware averaged during a proximity cycle.
 *         Follow the PROX_AVG definition parameter
 *
 * @direction: R/W
 * @Reset value: 0x50
 *
 * @retval: 0 is successful
 * @retval: -1 is write or read error
 *
 * @note: The binary search target field is used by the calibration feature to set the baseline value for PDATA when no target is present.
 *        For example, calibration of a device in open air, with no target, and BINSEARCH_TARGET setting of 2 causes the PDATA value to
 *        be approximately 15 counts. This feature is useful because it forces PDATA result to always be above zero.
 * @note: The PROX_AVG field sets the number of ADC samples that are averaged. Each ADC sample causes the programmed number of proximity
 *        pulses to be transmitted. Once all samples have been completed and the average is calculated, the proximity state machine will
 *        then pass this value directly to PDATA.
 */
int tmd2755_calib_cfg(uint8_t binsrch_target, uint8_t auto_offset_adj, uint8_t prox_avg);

/**
 * @brief: Proximity offset calibration status.
 *
 * @param: buf Pointer to storage for read data.
 *
 * bit 0: CALIB_FINISHED flag indicates that calibration has finished. This bit is a copy of the CINT bit in the STATUS register.
 *        It will be cleared when the CINT bit is cleared.
 * bit 2: OFFSET_ADJUSTED is set when the proximity offset has been automatically decremented if AUTO_OFFSET_ADJ = 1 (see CALIBCFG register).
          This bit can be cleared by writing 1 to it or setting AUTO_OFFSET_ADJ to 0.
 * other bit: Reserved. Must be set to default value.
 *
 * @direction: R
 * @Reset value: 0x00
 *
 * @retval: 0 is successful
 * @retval: -1 is write or read error
 */
int tmd2755_calib_stat(uint8_t *buf);

/**
 * @brief: Interrupt enables.
 *
 * @param: Follow the INTENAB bit parameter.
 * @direction: R/W
 * @Reset value: 0x00
 *
 * @retval: 0 is successful
 * @retval: -1 is write or read error
 */
int tmd2755_intenab(uint8_t isr_flag);

/**
 * @brief: Factory data, Reserved for factory use.
 *
 * @direction: R
 * @Reset value: 0x00-0xFF
 *
 * @retval: 0 is successful
 * @retval: -1 is write or read error
 */
int tmd2755_factory_data(void);

/**
 * @brief: test nine (must be set to 0x02).
 *
 * @param: Reserved. Must be set to 0x02.
 *
 * @direction: R
 * @Reset value: 0x0C
 *
 * @retval: 0 is successful
 * @retval: -1 is write or read error
 */
int tmd2755_test9(void);

/**
 * @brief Bind I2c to tmd2755
 *
 * @param i2c Pointer to the device structure for the driver instance.
 */
void tmd2755_i2c_init(const struct device *i2c);

#endif
