#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "esp_log.h"
#include "esp_sleep.h"

#include "shared.h"

#include "read_bme280.h"
#include "ulp_riscv.h"
#include "ulp_riscv_i2c.h"

extern const uint8_t ulp_main_bin_start[] asm("_binary_read_bme280_bin_start");
extern const uint8_t ulp_main_bin_end[]   asm("_binary_read_bme280_bin_end");

#define ULP_I2C_SDA_IO 1
#define ULP_I2C_SCL_IO 2

#define TIME_TO_ULP_SLEEP_MS 10 * 1000000 // 30 seconds  

static const char *TAG = "ULP";

static void init_ulp_program(void);
static void init_i2c_ulp(void);
static void setup_calib_data(bme280_calib_data *config);
static void setup_thresholds(sensor_thresholds *thresholds);

void app_main(void)
{
    vTaskDelay(pdMS_TO_TICKS(1000));

    esp_sleep_wakeup_cause_t cause = esp_sleep_get_wakeup_cause();

    if (cause != ESP_SLEEP_WAKEUP_ULP){
        ESP_LOGI(TAG, "Primeira inicialização ou acordado por outro motivo\n");

        init_i2c_ulp(); 

        vTaskDelay(pdMS_TO_TICKS(100));

        init_ulp_program();
    }
    if (cause == ESP_SLEEP_WAKEUP_ULP) {
        ESP_LOGI(TAG, "Acordado por ULP\n");

        ulp_riscv_timer_stop();

        sensor_thresholds *thresholds = (sensor_thresholds *)&ulp_thresholds;

        ESP_LOGI(TAG, "Limites definidos - Temperatura: %d, Pressão: %d, Umidade: %d\n", thresholds->temp_high_threshold, thresholds->press_high_threshold, thresholds->hum_high_threshold);
        ESP_LOGI(TAG,"Raw Pressure: %lu, Raw Temperature: %lu, Raw Humidity: %lu\n", ulp_raw_press_data, ulp_raw_temp_data, ulp_raw_hum_data);
        int32_t temp = ulp_temperature_data;
        ESP_LOGI(TAG,"Compensated Pressure: %.2f Pa, Compensated Temperature: %.2f °C, Compensated Humidity: %.2f %%\n", ulp_pressure_data / 256.0, temp / 100.0, ulp_humidity_data / 1024.0);
        //ESP_LOGI(TAG, "Teste: %lu\n", ulp_teste);
        
        ulp_riscv_timer_resume();
    }

    ESP_LOGI(TAG, "Entrando em Deep Sleep\n");

    esp_sleep_pd_config(ESP_PD_DOMAIN_RTC_PERIPH, ESP_PD_OPTION_ON);
    
    esp_sleep_enable_ulp_wakeup();
    esp_deep_sleep_start();

    // while(1){
    //     ESP_LOGI(TAG, "Calibration data: ");
    //     ESP_LOGI(TAG,"dig_T1: %lu, dig_T2: %d, dig_T3: %d", config->dig_T1, config->dig_T2, config->dig_T3);
    //     ESP_LOGI(TAG,"dig_P1: %u, dig_P2: %d, dig_P3: %d, dig_P4: %d, dig_P5: %d, dig_P6: %d, dig_P7: %d, dig_P8: %d, dig_P9: %d", 
    //              config->dig_P1, config->dig_P2, config->dig_P3, config->dig_P4, config->dig_P5, 
    //              config->dig_P6, config->dig_P7, config->dig_P8, config->dig_P9);
    //     ESP_LOGI(TAG,"dig_H1: %u, dig_H2: %d, dig_H3: %u, dig_H4: %d, dig_H5: %d, dig_H6: %d", 
    //              config->dig_H1, config->dig_H2, config->dig_H3, config->dig_H4, config->dig_H5, config->dig_H6);
    //     ESP_LOGI(TAG,"Raw Pressure: %lu, Raw Temperature: %lu, Raw Humidity: %lu\n", ulp_raw_press_data, ulp_raw_temp_data, ulp_raw_hum_data);
    //     int32_t temp = ulp_temperature_data;
    //     ESP_LOGI(TAG,"Compensated Pressure: %.2f Pa, Compensated Temperature: %.2f °C, Compensated Humidity: %.2f %%\n", ulp_pressure_data / 256.0, temp / 100.0, ulp_humidity_data / 1024.0);
    //     vTaskDelay(pdMS_TO_TICKS(2000));
    // }
}

void init_ulp_program(void)
{
    esp_err_t err = ulp_riscv_load_binary( ulp_main_bin_start, (ulp_main_bin_end - ulp_main_bin_start));
    
    ESP_ERROR_CHECK(err);

    ulp_riscv_cfg_t cfg = {
        .wakeup_source = ULP_RISCV_WAKEUP_SOURCE_TIMER,
    };

    // Configura os dados de calibração para a ULP
    bme280_calib_data *config = (bme280_calib_data *)&ulp_calib_data;
    sensor_thresholds *thresholds = (sensor_thresholds *)&ulp_thresholds;

    setup_calib_data(config);
    setup_thresholds(thresholds);

    ulp_set_wakeup_period(0, TIME_TO_ULP_SLEEP_MS);

    err = ulp_riscv_config_and_run(&cfg);
    ESP_ERROR_CHECK(err);
}

void init_i2c_ulp(void){
    esp_err_t ret = ESP_OK;
    
    const ulp_riscv_i2c_pin_cfg_t pin_cfg = {
        .sda_io_num = ULP_I2C_SDA_IO,
        .scl_io_num = ULP_I2C_SCL_IO,
        .sda_pullup_en = true,
        .scl_pullup_en = true,
    };

    const ulp_riscv_i2c_cfg_t i2c_cfg = {
        .i2c_pin_cfg = pin_cfg,
        ULP_RISCV_I2C_STANDARD_MODE_CONFIG()
    };

    ret = ulp_riscv_i2c_master_init(&i2c_cfg);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG,"Falha ao iniciar o LP I2C\n");
        abort();
    }

    ESP_LOGI(TAG,"LP I2C inicializado com sucesso\n");
}

void setup_calib_data(bme280_calib_data *config){
    uint8_t cal_data[26];
    uint8_t hum_data[7];

    ulp_riscv_i2c_master_set_slave_addr(BME280_I2C_ADDR);

    ulp_riscv_i2c_master_set_slave_reg_addr(BME280_REG_CALIB_START);
    ulp_riscv_i2c_master_read_from_device(cal_data, 26);

    config->dig_T1 = (uint16_t)(cal_data[1] << 8 | cal_data[0]);
    config->dig_T2 = (int16_t)(cal_data[3] << 8 | cal_data[2]);
    config->dig_T3 = (int16_t)(cal_data[5] << 8 | cal_data[4]);

    config->dig_P1 = (uint16_t)(cal_data[7] << 8 | cal_data[6]);
    config->dig_P2 = (int16_t)(cal_data[9] << 8 | cal_data[8]);
    config->dig_P3 = (int16_t)(cal_data[11] << 8 | cal_data[10]);
    config->dig_P4 = (int16_t)(cal_data[13] << 8 | cal_data[12]);
    config->dig_P5 = (int16_t)(cal_data[15] << 8 | cal_data[14]);
    config->dig_P6 = (int16_t)(cal_data[17] << 8 | cal_data[16]);
    config->dig_P7 = (int16_t)(cal_data[19] << 8 | cal_data[18]);
    config->dig_P8 = (int16_t)(cal_data[21] << 8 | cal_data[20]);
    config->dig_P9 = (int16_t)(cal_data[23] << 8 | cal_data[22]);

    ulp_riscv_i2c_master_set_slave_reg_addr(BME280_REG_CALIB_H1_ADDR);
    ulp_riscv_i2c_master_read_from_device(&hum_data[0], 1);

    ulp_riscv_i2c_master_set_slave_reg_addr(BME280_REG_CALIB_HUM_START);
    ulp_riscv_i2c_master_read_from_device(&hum_data[1], 7);

    config->dig_H1 = hum_data[0];
    config->dig_H2 = (int16_t)(hum_data[2] << 8 | hum_data[1]);
    config->dig_H3 = hum_data[3];
    config->dig_H4 = (int16_t)((hum_data[4] << 4) | (hum_data[5] & 0x0F));
    config->dig_H5 = (int16_t)((hum_data[6] << 4) | ((hum_data[5] >> 4) & 0x0F));
    config->dig_H6 = (int8_t)hum_data[7]; 
}

void setup_thresholds(sensor_thresholds *thresholds){
    thresholds->temp_high_threshold = 3000;
    thresholds->press_high_threshold = 110000 * 256;
    thresholds->hum_high_threshold = 80000 * 1024;
}