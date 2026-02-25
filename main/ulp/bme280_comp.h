#ifndef BME280_COMP_H
#define BME280_COMP_H

int32_t compensate_temperature(int32_t adc_T);
uint32_t compensate_pressure(int32_t adc_P);
uint32_t compensate_humidity(int32_t adc_H);

#endif