#ifndef SHARED_H
#define SHARED_H

#include <stdint.h>

#define BME280_I2C_ADDR 0x76
#define BME280_REG_DATA_START 0xF7
#define BME280_REG_CTRL_HUM 0xF2
#define BME280_REG_CTRL_MEAS 0xF4

#define BME280_CMD_HUM 0x01 // Humidity oversampling x1
#define BME280_CMD_PRESS_TEMP 0x25 // Pressure and Temperature oversampling x1, mode forced
#define BME280_TEMP_DELAY_FOR_READ_MS 20

#define BME280_REG_CALIB_START 0x88
#define BME280_REG_CALIB_H1_ADDR 0xA1
#define BME280_REG_CALIB_HUM_START 0xE1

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
} __attribute__((packed, aligned(4))) bme280_calib_data;

typedef struct {
    int32_t temp_high_threshold;
    uint32_t press_high_threshold;
    uint32_t hum_high_threshold;
} __attribute__((packed)) sensor_thresholds;

#endif