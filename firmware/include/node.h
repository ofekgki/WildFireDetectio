#pragma once
#include <stdint.h>
#include "esp_err.h"

typedef struct {
    // שישה בתים הופכים ל־12 תווים. המקום האחרון שמור לתו סיום המחרוזת.
    char text[13];
} node_id_t;

esp_err_t node_id_read(node_id_t *id);
