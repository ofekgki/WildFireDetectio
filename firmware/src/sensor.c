#include "sensor.h"
#include "dht11.h"
#include "driver/gpio.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

// זה הפין שמחובר לקו הנתונים של החיישן. שני הצדדים משתמשים באותו חוט.
#define DATA_PIN GPIO_NUM_4

esp_err_t sensor_init(void)
{
    // במצב Open Drain הבקר יכול למשוך את הקו לאפס או לשחרר אותו. נגד המשיכה מעלה אותו לאחד.
    gpio_config_t cfg = {
        // הזזה שמאלה בוחרת את הביט של הפין הרצוי בלבד.
        .pin_bit_mask = 1ULL << DATA_PIN,
        .mode = GPIO_MODE_INPUT_OUTPUT_OD,
        .pull_up_en = GPIO_PULLUP_ENABLE,
    };
    esp_err_t err = gpio_config(&cfg);
    if (err != ESP_OK) return err;
    err = gpio_set_level(DATA_PIN, 1);
    // אחרי שחרור הקו נותנים לחיישן 1.1 שניות להתייצב.
    if (err == ESP_OK) vTaskDelay(pdMS_TO_TICKS(1100));
    return err;
}

// Keep interrupts enabled. Reject interrupted frames instead of stalling radio tasks.
// מודדים במיקרו־שניות כמה זמן הקו נשאר ברמה הנתונה. אחרי 120 מחזירים מינוס אחד כדי לא להיתקע.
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
    // בקשת מדידה מתחילה בהורדת הקו למשך כ־20 מילישניות. מוסיפים פעימת שעון כדי לא לקצר את ההמתנה.
    esp_err_t err = gpio_set_level(DATA_PIN, 0);
    if (err != ESP_OK) return err;
    vTaskDelay(pdMS_TO_TICKS(20) + 1);
    err = gpio_set_level(DATA_PIN, 1);
    if (err != ESP_OK) return err;
    // לאחר שחרור הקו מחכים לתגובת החיישן הכוללת פעימה נמוכה ואחריה פעימה גבוהה.
    if (pulse_us(1) < 0 || pulse_us(0) < 50 || pulse_us(1) < 50)
        return ESP_ERR_TIMEOUT;

    // החיישן שולח 40 ביטים. כל שמונה ביטים מרכיבים בית, מהביט המשמעותי ביותר לקטן ביותר.
    uint8_t bytes[5] = {0};
    for (int bit = 0; bit < 40; ++bit) {
        int low = pulse_us(0);
        int high = pulse_us(1);
        if (low < 0 || high < 0) return ESP_ERR_TIMEOUT;
        // משך הפעימה הגבוהה קובע את ערך הביט. פוסלים משכים חריגים או כאלה שבין אפס לאחד.
        if (low < 30 || low > 75 || high < 12 || high > 95 ||
            (high > 40 && high < 55)) return ESP_ERR_INVALID_RESPONSE;
        // חלוקה שלמה בשמונה בוחרת את הבית. מזיזים את הביטים הקודמים שמאלה ומוסיפים את הביט החדש מימין.
        bytes[bit / 8] = (bytes[bit / 8] << 1) | (high >= 55);
    }
    return dht11_decode(bytes, celsius, humidity_pct) ? ESP_OK : ESP_ERR_INVALID_RESPONSE;
}
