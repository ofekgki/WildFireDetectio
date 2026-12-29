#include "sensor.h"
#include "dht11.h"
#include "driver/gpio.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define DATA_PIN GPIO_NUM_4

esp_err_t sensor_init(void)
{
    gpio_config_t cfg = {
        .pin_bit_mask = 1ULL << DATA_PIN,
        .mode = GPIO_MODE_INPUT_OUTPUT_OD,
        .pull_up_en = GPIO_PULLUP_ENABLE,
    };
    esp_err_t err = gpio_config(&cfg);
    if (err != ESP_OK) return err;
    err = gpio_set_level(DATA_PIN, 1);
    if (err == ESP_OK) vTaskDelay(pdMS_TO_TICKS(1100));
    return err;
}

// Keep interrupts enabled. Reject interrupted frames instead of stalling radio tasks.
static int pulse_us(int level)
{
    int64_t start = esp_timer_get_time();
    while (gpio_get_level(DATA_PIN) == level) {
        if (esp_timer_get_time() - start > 120) return -1;
    }
    int64_t elapsed = esp_timer_get_time() - start;
    return elapsed > 120 ? -1 : (int)elapsed;
}

esp_err_t sensor_read(float *celsius, float *humidity_pct)
{
    if (!gpio_get_level(DATA_PIN)) return ESP_ERR_INVALID_STATE;
    esp_err_t err = gpio_set_level(DATA_PIN, 0);
    if (err != ESP_OK) return err;
    vTaskDelay(pdMS_TO_TICKS(20) + 1);
    err = gpio_set_level(DATA_PIN, 1);
    if (err != ESP_OK) return err;
    if (pulse_us(1) < 0 || pulse_us(0) < 50 || pulse_us(1) < 50)
        return ESP_ERR_TIMEOUT;

    uint8_t bytes[5] = {0};
    for (int bit = 0; bit < 40; ++bit) {
        int low = pulse_us(0);
        int high = pulse_us(1);
        if (low < 0 || high < 0) return ESP_ERR_TIMEOUT;
        if (low < 30 || low > 75 || high < 12 || high > 95 ||
            (high > 40 && high < 55)) return ESP_ERR_INVALID_RESPONSE;
        bytes[bit / 8] = (bytes[bit / 8] << 1) | (high >= 55);
    }
    return dht11_decode(bytes, celsius, humidity_pct) ? ESP_OK : ESP_ERR_INVALID_RESPONSE;
}
