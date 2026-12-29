#include "../firmware/src/dht11.h"
#include <assert.h>

// הבדיקות מדמות את חמשת הבתים שהחיישן שולח. אם תנאי בתוך assert נכשל, הבדיקה נעצרת.
int main(void)
{
    float c = 0, rh = 0;
    assert(dht11_decode((uint8_t[]){55,0,24,0,79}, &c, &rh));
    assert(c == 24 && rh == 55);
    assert(dht11_decode((uint8_t[]){60,5,23,5,93}, &c, &rh));
    assert(c == 23.5f && rh == 60.5f);
    // משנים את סכום הביקורת ובודקים שהפענוח נכשל. גם קלט פגום אחר צריך להשאיר את הפלט הקודם ללא שינוי.
    assert(!dht11_decode((uint8_t[]){55,0,24,0,78}, &c, &rh));
    assert(!dht11_decode((uint8_t[]){0}, &c, &rh));
    assert(!dht11_decode((uint8_t[]){101,0,24,0,125}, &c, &rh));
    assert(!dht11_decode((uint8_t[]){55,10,24,0,89}, &c, &rh));
    assert(c == 23.5f && rh == 60.5f);
    // בודקים את הגבול המדויק ואת החריגה בעשירית מעלה. בשני המקרים הערך צריך להישמר.
    assert(dht11_decode((uint8_t[]){55,0,50,0,105}, &c, &rh));
    assert(c == 50 && !dht11_out_of_range(c, rh));
    assert(dht11_decode((uint8_t[]){55,0,50,1,106}, &c, &rh));
    assert(c == 50.1f && dht11_out_of_range(c, rh));
    assert(dht11_decode((uint8_t[]){55,0,53,0,108}, &c, &rh));
    assert(c == 53 && dht11_out_of_range(c, rh));
    assert(dht11_decode((uint8_t[]){91,0,24,0,115}, &c, &rh));
    assert(dht11_out_of_range(c, rh));
    assert(dht11_out_of_range(24, 19));
    assert(!dht11_out_of_range(24, 20));
    assert(!dht11_out_of_range(24, 90));
}
