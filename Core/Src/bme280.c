#include "bme280.h"
#include <string.h>

#define I2C_TIMEOUT_MS  100U

static HAL_StatusTypeDef reg_read(bme280_handle_t *dev, uint8_t reg,
                                   uint8_t *buf, uint16_t len)
{
    HAL_StatusTypeDef ret;
    ret = HAL_I2C_Master_Transmit(dev->hi2c, dev->addr, &reg, 1, I2C_TIMEOUT_MS);
    if (ret != HAL_OK) return ret;
    return HAL_I2C_Master_Receive(dev->hi2c, dev->addr, buf, len, I2C_TIMEOUT_MS);
}

static HAL_StatusTypeDef reg_write(bme280_handle_t *dev, uint8_t reg, uint8_t val)
{
    uint8_t buf[2] = {reg, val};
    return HAL_I2C_Master_Transmit(dev->hi2c, dev->addr, buf, 2, I2C_TIMEOUT_MS);
}

static HAL_StatusTypeDef load_calibration(bme280_handle_t *dev)
{
    uint8_t raw[26];
    uint8_t raw2[7];
    bme280_calib_t *c = &dev->calib;

    if (reg_read(dev, BME280_REG_CALIB_00, raw, 26) != HAL_OK) return HAL_ERROR;
    if (reg_read(dev, BME280_REG_CALIB_26, raw2, 7)  != HAL_OK) return HAL_ERROR;

    c->dig_T1 = (uint16_t)(raw[1]  << 8) | raw[0];
    c->dig_T2 = (int16_t) (raw[3]  << 8) | raw[2];
    c->dig_T3 = (int16_t) (raw[5]  << 8) | raw[4];
    c->dig_P1 = (uint16_t)(raw[7]  << 8) | raw[6];
    c->dig_P2 = (int16_t) (raw[9]  << 8) | raw[8];
    c->dig_P3 = (int16_t) (raw[11] << 8) | raw[10];
    c->dig_P4 = (int16_t) (raw[13] << 8) | raw[12];
    c->dig_P5 = (int16_t) (raw[15] << 8) | raw[14];
    c->dig_P6 = (int16_t) (raw[17] << 8) | raw[16];
    c->dig_P7 = (int16_t) (raw[19] << 8) | raw[18];
    c->dig_P8 = (int16_t) (raw[21] << 8) | raw[20];
    c->dig_P9 = (int16_t) (raw[23] << 8) | raw[22];
    c->dig_H1 = raw[25];

    c->dig_H2 = (int16_t)(raw2[1] << 8) | raw2[0];
    c->dig_H3 = raw2[2];
    c->dig_H4 = (int16_t)(raw2[3] << 4) | (raw2[4] & 0x0F);
    c->dig_H5 = (int16_t)(raw2[5] << 4) | (raw2[4] >> 4);
    c->dig_H6 = (int8_t)raw2[6];

    return HAL_OK;
}

/* Compensation formulas from BME280 datasheet section 8.2 */
static float compensate_temperature(bme280_calib_t *c, int32_t adc_T)
{
    int32_t var1, var2;
    var1 = ((((adc_T >> 3) - ((int32_t)c->dig_T1 << 1))) * (int32_t)c->dig_T2) >> 11;
    var2 = (((((adc_T >> 4) - (int32_t)c->dig_T1) *
              ((adc_T >> 4) - (int32_t)c->dig_T1)) >> 12) * (int32_t)c->dig_T3) >> 14;
    c->t_fine = var1 + var2;
    return (float)((c->t_fine * 5 + 128) >> 8) / 100.0f;
}

static float compensate_pressure(bme280_calib_t *c, int32_t adc_P)
{
    int64_t var1, var2, p;
    var1 = (int64_t)c->t_fine - 128000;
    var2 = var1 * var1 * (int64_t)c->dig_P6;
    var2 += (var1 * (int64_t)c->dig_P5) << 17;
    var2 += (int64_t)c->dig_P4 << 35;
    var1  = ((var1 * var1 * (int64_t)c->dig_P3) >> 8) +
            ((var1 * (int64_t)c->dig_P2) << 12);
    var1  = (((int64_t)1 << 47) + var1) * (int64_t)c->dig_P1 >> 33;
    if (var1 == 0) return 0.0f;
    p    = 1048576 - adc_P;
    p    = (((p << 31) - var2) * 3125) / var1;
    var1 = ((int64_t)c->dig_P9 * (p >> 13) * (p >> 13)) >> 25;
    var2 = ((int64_t)c->dig_P8 * p) >> 19;
    p    = ((p + var1 + var2) >> 8) + ((int64_t)c->dig_P7 << 4);
    return (float)p / 25600.0f;
}

static float compensate_humidity(bme280_calib_t *c, int32_t adc_H)
{
    int32_t x;
    x  = c->t_fine - 76800;
    x  = (((adc_H << 14) - ((int32_t)c->dig_H4 << 20) - ((int32_t)c->dig_H5 * x)) +
           16384) >> 15;
    x *= ((((((x * (int32_t)c->dig_H6) >> 10) *
             (((x * (int32_t)c->dig_H3) >> 11) + 32768)) >> 10) + 2097152) *
           (int32_t)c->dig_H2 + 8192) >> 14;
    x -= ((((x >> 15) * (x >> 15)) >> 7) * (int32_t)c->dig_H1) >> 4;
    x  = x < 0 ? 0 : x;
    x  = x > 419430400 ? 419430400 : x;
    return (float)(x >> 12) / 1024.0f;
}

HAL_StatusTypeDef bme280_init(bme280_handle_t *dev, I2C_HandleTypeDef *hi2c,
                               uint8_t addr, bme280_config_t *cfg)
{
    uint8_t chip_id;

    dev->hi2c = hi2c;
    dev->addr = addr << 1;
    memcpy(&dev->config, cfg, sizeof(bme280_config_t));

    if (reg_read(dev, BME280_REG_CHIP_ID, &chip_id, 1) != HAL_OK) return HAL_ERROR;
    if (chip_id != BME280_CHIP_ID) return HAL_ERROR;

    if (bme280_soft_reset(dev) != HAL_OK) return HAL_ERROR;
    HAL_Delay(10);

    if (load_calibration(dev) != HAL_OK) return HAL_ERROR;

    /* humidity oversampling must be set before ctrl_meas */
    uint8_t hum_val = cfg->os_hum & 0x07;
    if (reg_write(dev, BME280_REG_CTRL_HUM, hum_val) != HAL_OK) return HAL_ERROR;

    uint8_t config_val = ((cfg->standby & 0x07) << 5) | ((cfg->filter & 0x07) << 2);
    if (reg_write(dev, BME280_REG_CONFIG, config_val) != HAL_OK) return HAL_ERROR;

    uint8_t meas_val = ((cfg->os_temp & 0x07) << 5) |
                       ((cfg->os_press & 0x07) << 2) |
                       (cfg->mode & 0x03);
    if (reg_write(dev, BME280_REG_CTRL_MEAS, meas_val) != HAL_OK) return HAL_ERROR;

    return HAL_OK;
}

HAL_StatusTypeDef bme280_read(bme280_handle_t *dev, bme280_data_t *out)
{
    uint8_t raw[8];

    /* Wait for measurement to complete in forced mode */
    if (dev->config.mode == BME280_MODE_FORCED) {
        uint8_t status;
        uint32_t timeout = HAL_GetTick() + 100;
        do {
            if (reg_read(dev, BME280_REG_STATUS, &status, 1) != HAL_OK) return HAL_ERROR;
            if (HAL_GetTick() > timeout) return HAL_TIMEOUT;
        } while (status & 0x08);
    }

    if (reg_read(dev, BME280_REG_PRESS_MSB, raw, 8) != HAL_OK) return HAL_ERROR;

    int32_t adc_P = ((int32_t)raw[0] << 12) | ((int32_t)raw[1] << 4) | (raw[2] >> 4);
    int32_t adc_T = ((int32_t)raw[3] << 12) | ((int32_t)raw[4] << 4) | (raw[5] >> 4);
    int32_t adc_H = ((int32_t)raw[6] << 8)  |  (int32_t)raw[7];

    out->temperature = compensate_temperature(&dev->calib, adc_T);
    out->pressure    = compensate_pressure(&dev->calib, adc_P);
    out->humidity    = compensate_humidity(&dev->calib, adc_H);

    return HAL_OK;
}

HAL_StatusTypeDef bme280_set_mode(bme280_handle_t *dev, bme280_mode_t mode)
{
    uint8_t reg;
    if (reg_read(dev, BME280_REG_CTRL_MEAS, &reg, 1) != HAL_OK) return HAL_ERROR;
    reg = (reg & 0xFC) | (mode & 0x03);
    dev->config.mode = mode;
    return reg_write(dev, BME280_REG_CTRL_MEAS, reg);
}

HAL_StatusTypeDef bme280_soft_reset(bme280_handle_t *dev)
{
    return reg_write(dev, BME280_REG_RESET, BME280_RESET_CMD);
}
