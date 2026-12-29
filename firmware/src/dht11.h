#pragma once
#include <stdbool.h>
#include <stdint.h>

// אלו גבולות האזהרה שהגדרנו בתוכנה. בדיוק 50 מעלות עדיין בטווח.
static inline bool dht11_out_of_range(float c, float rh)
{
    return c < 0 || c > 50 || rh < 20 || rh > 90;
}

// סדר הבתים הוא לחות שלמה, עשיריות לחות, טמפרטורה שלמה, עשיריות מעלה וסכום ביקורת.
static inline bool dht11_decode(const uint8_t data[5], float *c, float *rh)
{
    // ההמרה לבית משאירה רק את שמונת הביטים הנמוכים של הסכום. כל ספרת עשיריות חייבת להיות בין 0 ל־9.
    if ((uint8_t)(data[0]+data[1]+data[2]+data[3]) != data[4] ||
        data[1] > 9 || data[3] > 9) return false;
    // לדוגמה, 57 ואחריו 3 מייצגים לחות של 57.3 אחוזים. החלוקה במספר עשרוני שומרת את השבר.
    float humidity = data[0] + data[1] / 10.0f;
    float temperature = data[2] + data[3] / 10.0f;
    // פוסלים לחות בלתי אפשרית או הודעה שכולה אפסים. חריגה מטווח העבודה נבדקת בנפרד.
    if (humidity > 100 || (humidity == 0 && temperature == 0)) return false;
    *rh = humidity;
    *c = temperature;
    return true;
}
