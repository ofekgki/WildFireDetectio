#include "sampling.h"
#include "sensor.h"
#include "dht11.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include <math.h>

#ifndef SAMPLE_PERIOD_MS
#define SAMPLE_PERIOD_MS 5000
#endif
_Static_assert(SAMPLE_PERIOD_MS >= 2000 && SAMPLE_PERIOD_MS <= 3600000,
               "Sample period must be between 2 seconds and 1 hour");

static QueueHandle_t latest;
static node_id_t source;

static void sample_task(void *arg)
{
    TickType_t wake;
    const TickType_t period = pdMS_TO_TICKS(SAMPLE_PERIOD_MS);
    bool initialized = sensor_init() == ESP_OK;
    wake = xTaskGetTickCount();
    for (;;) {
        sample_t s = {.origin = source, .celsius = NAN, .humidity_pct = NAN};
        s.status = initialized ? ESP_OK : sensor_init();
        initialized = s.status == ESP_OK;
        if (initialized) {
            s.status = sensor_read(&s.celsius, &s.humidity_pct);
            if (s.status == ESP_OK && (!isfinite(s.celsius) ||
                !isfinite(s.humidity_pct) || s.humidity_pct < 0 || s.humidity_pct > 100))
                s.status = ESP_ERR_INVALID_RESPONSE;
        }
        if (s.status != ESP_OK) s.celsius = s.humidity_pct = NAN;
        else s.out_of_range = dht11_out_of_range(s.celsius, s.humidity_pct);
        xQueueOverwrite(latest, &s);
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
    if (xTaskCreate(sample_task, "sampling", 4096, NULL, 2, NULL) != pdPASS) {
        vQueueDelete(latest);
        latest = NULL;
        return ESP_ERR_NO_MEM;
    }
    return ESP_OK;
}

bool sampling_take_latest(sample_t *out)
{
    return latest && out && xQueueReceive(latest, out, 0) == pdTRUE;
}
