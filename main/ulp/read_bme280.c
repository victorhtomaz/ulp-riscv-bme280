#include "ulp_riscv.h"
#include "ulp_riscv_utils.h"
#include "ulp_riscv_i2c_ulp_core.h"
#include "../shared.h"
#include "bme280_comp.h"

uint32_t raw_press_data;
uint32_t raw_temp_data;
uint32_t raw_hum_data;

uint32_t pressure_data;
int32_t temperature_data;
uint32_t humidity_data;

sensor_thresholds thresholds;

void cfg_humidity_sensor(void){
    uint8_t ctrl_hum = BME280_CMD_HUM;

    ulp_riscv_i2c_master_set_slave_reg_addr(BME280_REG_CTRL_HUM);
    ulp_riscv_i2c_master_write_to_device(&ctrl_hum, 1);
}

void cfg_press_and_temp_sensor(void){
    uint8_t ctrl_meas = BME280_CMD_PRESS_TEMP;

    ulp_riscv_i2c_master_set_slave_reg_addr(BME280_REG_CTRL_MEAS);
    ulp_riscv_i2c_master_write_to_device(&ctrl_meas, 1);
}

void read_sensor_data(){
    uint8_t data[8];

    ulp_riscv_i2c_master_set_slave_reg_addr(BME280_REG_DATA_START);
    ulp_riscv_i2c_master_read_from_device(data, 8);

    int32_t raw_press = (int32_t)((data[0] << 12) | (data[1] << 4) | (data[2] >> 4));
    int32_t raw_temp = (int32_t)((data[3] << 12) | (data[4] << 4) | (data[5] >> 4));
    int32_t raw_hum = (int32_t)((data[6] << 8) | data[7]);

    raw_press_data = raw_press;
    raw_temp_data = raw_temp;
    raw_hum_data = raw_hum;
    
    temperature_data = compensate_temperature(raw_temp);
    pressure_data = compensate_pressure(raw_press);
    humidity_data = compensate_humidity(raw_hum);
}

void main(void){
    ulp_riscv_i2c_master_set_slave_addr(BME280_I2C_ADDR);

    //Configura o sensor BME280
    cfg_humidity_sensor();
    cfg_press_and_temp_sensor();

    //Delay para leitura do sensor
    ulp_riscv_delay_cycles(BME280_TEMP_DELAY_FOR_READ_MS * ULP_RISCV_CYCLES_PER_MS);

    read_sensor_data();

    if ((int32_t)temperature_data > (int32_t)thresholds.temp_high_threshold || 
        pressure_data > thresholds.press_high_threshold || 
        humidity_data > thresholds.hum_high_threshold) {

        ulp_riscv_wakeup_main_processor();
    }
}