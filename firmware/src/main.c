#include "esp_chip_info.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

void app_main(void)
{
    esp_chip_info_t chip;
    esp_chip_info(&chip);
    ESP_LOGI("wildfire", "Heltec WiFi LoRa 32 V4 | %s | cores=%d | revision=%d",
             CONFIG_IDF_TARGET, chip.cores, chip.revision);
    for (;;) {
        ESP_LOGI("wildfire", "Heartbeat");
        vTaskDelay(pdMS_TO_TICKS(2000));
    }
}
