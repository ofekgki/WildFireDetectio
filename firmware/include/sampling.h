#pragma once
#include "node.h"
#include <stdbool.h>

// כל דגימה כוללת את מזהה המקור, טמפרטורה בצלזיוס, לחות יחסית באחוזים ומצב הקריאה.
typedef struct {
    node_id_t origin;
    float celsius;
    float humidity_pct;
    // קודם בודקים את status. רק אם הקריאה הצליחה, בודקים אם הערכים חורגים מהטווח.
    esp_err_t status;  // ESP_OK means the frame decoded successfully.
    bool out_of_range;  // Display only, outside the configured sensor limits.
} sample_t;

esp_err_t sampling_start(node_id_t origin);
bool sampling_take_latest(sample_t *out);
