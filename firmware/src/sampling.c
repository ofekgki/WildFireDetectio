#include "sampling.h"
#include "sensor.h"
#include "dht11.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include <math.h>

// זמן הדגימה מוגדר במילישניות ב־platformio.ini. אם חסרה הגדרה, משתמשים בחמש שניות.
#ifndef SAMPLE_PERIOD_MS
#define SAMPLE_PERIOD_MS 5000
#endif
// בדיקה בזמן הקומפילציה מונעת בנייה עם מרווח דגימה מחוץ לגבולות שבחרנו.
_Static_assert(SAMPLE_PERIOD_MS >= 2000 && SAMPLE_PERIOD_MS <= 3600000,
               "Sample period must be between 2 seconds and 1 hour");

static QueueHandle_t latest;
static node_id_t source;

// משימה עצמאית של FreeRTOS. היא יכולה להמתין לחיישן בזמן שהלולאה הראשית ממשיכה לעבוד.
static void sample_task(void *arg)
{
    TickType_t wake;
    // ממירים מילישניות ליחידות השעון של מערכת ההפעלה.
    const TickType_t period = pdMS_TO_TICKS(SAMPLE_PERIOD_MS);
    bool initialized = sensor_init() == ESP_OK;
    wake = xTaskGetTickCount();
    for (;;) {
        // מתחילים כל ניסיון בלי ערכים מספריים כדי שכשל לא יחזיר בטעות מדידה קודמת.
        sample_t s = {.origin = source, .celsius = NAN, .humidity_pct = NAN};
        // אם האתחול כבר הצליח, מדלגים עליו. אחרת מנסים לאתחל שוב.
        s.status = initialized ? ESP_OK : sensor_init();
        initialized = s.status == ESP_OK;
        if (initialized) {
            s.status = sensor_read(&s.celsius, &s.humidity_pct);
            if (s.status == ESP_OK && (!isfinite(s.celsius) ||
                !isfinite(s.humidity_pct) || s.humidity_pct < 0 || s.humidity_pct > 100))
                s.status = ESP_ERR_INVALID_RESPONSE;
        }
        // בכשל מוחקים את המספרים. בחריגה מהטווח שומרים אותם ומסמנים אזהרה.
        if (s.status != ESP_OK) s.celsius = s.humidity_pct = NAN;
        else s.out_of_range = dht11_out_of_range(s.celsius, s.humidity_pct);
        // בתור יש מקום לדגימה אחת בלבד. דגימה חדשה מחליפה את הקודמת גם אם טרם נקראה.
        xQueueOverwrite(latest, &s);
        // ממתינים עד למועד המתוכנן כדי שזמן הקריאה לא יצטבר. אם איחרנו, ממתינים מחזור מלא ומתחילים מחדש.
        if (xTaskDelayUntil(&wake, period) == pdFALSE) {
            vTaskDelay(period);
            wake = xTaskGetTickCount();
        }
    }
}

esp_err_t sampling_start(node_id_t origin)
{
    if (latest) return ESP_ERR_INVALID_STATE;
    source = origin;
    latest = xQueueCreate(1, sizeof(sample_t));
    if (!latest) return ESP_ERR_NO_MEM;
    // מקצים למשימה מחסנית של 4096 בתים ועדיפות 2. אם היצירה נכשלת, משחררים את התור.
    if (xTaskCreate(sample_task, "sampling", 4096, NULL, 2, NULL) != pdPASS) {
        vQueueDelete(latest);
        latest = NULL;
        return ESP_ERR_NO_MEM;
    }
    return ESP_OK;
}

bool sampling_take_latest(sample_t *out)
{
    // אפס בסוף הקריאה פירושו שאין המתנה. הצלחה מעתיקה את הדגימה אל out ומסירה אותה מהתור.
    return latest && out && xQueueReceive(latest, out, 0) == pdTRUE;
}
