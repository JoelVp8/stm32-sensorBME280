#ifndef BME280_H
#define BME280_H

#include "stm32f4xx_hal.h"
#include <stdint.h>

/* I2C address (SDO pin low → 0x76, high → 0x77) */
#define BME280_ADDR_LOW   0x76U
#define BME280_ADDR_HIGH  0x77U
#define BME280_I2C_ADDR   (BME280_ADDR_LOW << 1)

/* Register map */
#define BME280_REG_CHIP_ID      0xD0U
#define BME280_REG_RESET        0xE0U
#define BME280_REG_CTRL_HUM     0xF2U
#define BME280_REG_STATUS       0xF3U
#define BME280_REG_CTRL_MEAS    0xF4U
#define BME280_REG_CONFIG       0xF5U
#define BME280_REG_PRESS_MSB    0xF7U
#define BME280_REG_CALIB_00     0x88U
#define BME280_REG_CALIB_26     0xE1U

#define BME280_CHIP_ID          0x60U
#define BME280_RESET_CMD        0xB6U

/* Oversampling options */
typedef enum {
    BME280_OS_SKIP = 0,
    BME280_OS_X1   = 1,
    BME280_OS_X2   = 2,
    BME280_OS_X4   = 3,
    BME280_OS_X8   = 4,
    BME280_OS_X16  = 5
} bme280_os_t;

/* Power modes */
typedef enum {
    BME280_MODE_SLEEP  = 0,
    BME280_MODE_FORCED = 1,
    BME280_MODE_NORMAL = 3
} bme280_mode_t;

/* Standby time (normal mode) */
typedef enum {
    BME280_STANDBY_0_5MS  = 0,
    BME280_STANDBY_62_5MS = 1,
    BME280_STANDBY_125MS  = 2,
    BME280_STANDBY_250MS  = 3,
    BME280_STANDBY_500MS  = 4,
    BME280_STANDBY_1000MS = 5,
    BME280_STANDBY_10MS   = 6,
    BME280_STANDBY_20MS   = 7
} bme280_standby_t;

/* IIR filter coefficient */
typedef enum {
    BME280_FILTER_OFF = 0,
    BME280_FILTER_2   = 1,
    BME280_FILTER_4   = 2,
    BME280_FILTER_8   = 3,
    BME280_FILTER_16  = 4
} bme280_filter_t;

/* Calibration data */
typedef struct {
    uint16_t dig_T1;
    int16_t  dig_T2;
    int16_t  dig_T3;
    uint16_t dig_P1;
    int16_t  dig_P2;
    int16_t  dig_P3;
    int16_t  dig_P4;
    int16_t  dig_P5;
    int16_t  dig_P6;
    int16_t  dig_P7;
    int16_t  dig_P8;
    int16_t  dig_P9;
    uint8_t  dig_H1;
    int16_t  dig_H2;
    uint8_t  dig_H3;
    int16_t  dig_H4;
    int16_t  dig_H5;
    int8_t   dig_H6;
    int32_t  t_fine;
} bme280_calib_t;

/* Configuration */
typedef struct {
    bme280_os_t      os_temp;
    bme280_os_t      os_press;
    bme280_os_t      os_hum;
    bme280_mode_t    mode;
    bme280_standby_t standby;
    bme280_filter_t  filter;
} bme280_config_t;

/* Compensated readings */
typedef struct {
    float temperature;   /* degrees Celsius */
    float pressure;      /* hPa */
    float humidity;      /* % relative humidity */
} bme280_data_t;

/* Handle */
typedef struct {
    I2C_HandleTypeDef *hi2c;
    uint8_t            addr;
    bme280_calib_t     calib;
    bme280_config_t    config;
} bme280_handle_t;

/* API */
HAL_StatusTypeDef bme280_init(bme280_handle_t *dev, I2C_HandleTypeDef *hi2c,
                               uint8_t addr, bme280_config_t *cfg);
HAL_StatusTypeDef bme280_read(bme280_handle_t *dev, bme280_data_t *out);
HAL_StatusTypeDef bme280_set_mode(bme280_handle_t *dev, bme280_mode_t mode);
HAL_StatusTypeDef bme280_soft_reset(bme280_handle_t *dev);

#endif /* BME280_H */
