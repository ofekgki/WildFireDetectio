#pragma once
#include <stdbool.h>
#include <stdint.h>

static inline bool dht11_out_of_range(float c, float rh)
{
    return c < 0 || c > 50 || rh < 20 || rh > 90;
}

static inline bool dht11_decode(const uint8_t data[5], float *c, float *rh)
{
    if ((uint8_t)(data[0]+data[1]+data[2]+data[3]) != data[4] ||
        data[1] > 9 || data[3] > 9) return false;
    float humidity = data[0] + data[1] / 10.0f;
    float temperature = data[2] + data[3] / 10.0f;
    if (humidity > 100 || (humidity == 0 && temperature == 0)) return false;
    *rh = humidity;
    *c = temperature;
    return true;
}
