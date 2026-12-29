#pragma once
#include "esp_err.h"

esp_err_t sensor_init(void);
// הפונקציה מחזירה קוד מצב. שני המצביעים מאפשרים לה לכתוב את תוצאות המדידה אצל הקורא.
esp_err_t sensor_read(float *celsius, float *humidity_pct);
