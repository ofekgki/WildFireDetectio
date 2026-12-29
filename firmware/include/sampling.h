#pragma once
#include "node.h"
#include <stdbool.h>

typedef struct {
    node_id_t origin;
    float celsius;
    float humidity_pct;
    esp_err_t status;  // ESP_OK means the frame decoded successfully.
    bool out_of_range;  // Display only, outside the configured sensor limits.
} sample_t;

esp_err_t sampling_start(node_id_t origin);
bool sampling_take_latest(sample_t *out);
