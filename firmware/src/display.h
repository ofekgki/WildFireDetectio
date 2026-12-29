#pragma once
#include "sampling.h"
esp_err_t display_init(void);
// מציירים את הדגימה בלי לשנות אותה. ערך ההחזרה מדווח אם הכתיבה למסך הצליחה.
esp_err_t display_sample(const sample_t *s);
