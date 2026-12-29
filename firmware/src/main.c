#include "display.h"
#include "sampling.h"
#include "esp_chip_info.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

// נקודת הכניסה של ESP-IDF. מתחילים בזיהוי הבקר, מפעילים את המסך ואז את משימת הדגימה.
void app_main(void)
{
    esp_chip_info_t chip;
    esp_chip_info(&chip);
    ESP_LOGI("wildfire", "Heltec WiFi LoRa 32 V4 | %s | cores=%d | revision=%d",
             CONFIG_IDF_TARGET, chip.cores, chip.revision);
    node_id_t id;
    // כשל בזיהוי עוצר את התוכנית כדי שלא נפיק דגימות בלי מזהה מקור.
    ESP_ERROR_CHECK(node_id_read(&id));
    ESP_LOGI("wildfire", "Node ID: %s", id.text);
    // אם המסך לא מגיב, ממשיכים לדגום ולדווח למחשב דרך החיבור הטורי.
    bool oled = display_init() == ESP_OK;
    ESP_ERROR_CHECK(sampling_start(id));
    for (;;) {
        sample_t s;
        // הסימן & מעביר את הכתובת של s כדי שהפונקציה תוכל למלא אותו בדגימה חדשה.
        if (sampling_take_latest(&s)) {
            if (oled) {
                esp_err_t result = display_sample(&s);
                ESP_LOGI("wildfire", "OLED update: %s", esp_err_to_name(result));
            }
            if (s.status == ESP_OK) {
                ESP_LOGI("wildfire", "%s %.2f C %.2f %%RH%s", s.origin.text, s.celsius, s.humidity_pct,
                         s.out_of_range ? " OUT OF RANGE" : "");
            } else {
                ESP_LOGW("wildfire", "%s invalid sample: %s", s.origin.text, esp_err_to_name(s.status));
            }
        }
        // הודעת חיים נשלחת גם כשאין מדידה חדשה. הלולאה בודקת את התור כל כשתי שניות.
        ESP_LOGI("wildfire", "Heartbeat");
        vTaskDelay(pdMS_TO_TICKS(2000));
    }
}
