#include "driver/gpio.h"
#include "display.h"
#include "driver/i2c_master.h"
#include "esp_check.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <stdio.h>
#include <string.h>

#define TAG "oled"
// אם אחת הפעולות נכשלת, מדפיסים את שמה ומחזירים מיד את קוד השגיאה.
#define CHECK(call) ESP_RETURN_ON_ERROR(call, TAG, #call)
static i2c_master_dev_handle_t screen;
// בית בקרה ואחריו תמונה של 128 על 64 פיקסלים. כל בית בתמונה מייצג שמונה פיקסלים אנכיים.
static uint8_t frame[1 + 128*8];

// Five columns per glyph, top pixel in bit zero.
// כל תו מצויר בחמש עמודות. כל ביט דולק מציין פיקסל מואר. הכוכבית מייצגת סימן מעלות.
static const uint8_t glyphs[128][5] = {
 ['G']={62,65,73,73,122},
 ['0']={62,81,73,69,62}, ['1']={0,66,127,64,0}, ['2']={98,81,73,73,70},
 ['3']={34,65,73,73,54}, ['4']={24,20,18,127,16}, ['5']={39,69,69,69,57},
 ['6']={62,73,73,73,50}, ['7']={1,113,9,5,3}, ['8']={54,73,73,73,54},
 ['9']={38,73,73,73,62}, ['A']={126,9,9,9,126}, ['B']={127,73,73,73,54},
 ['C']={62,65,65,65,34}, ['D']={127,65,65,34,28}, ['E']={127,73,73,73,65},
 ['F']={127,9,9,9,1}, ['H']={127,8,8,8,127}, ['I']={0,65,127,65,0},
 ['M']={127,2,12,2,127}, ['N']={127,4,8,16,127}, ['O']={62,65,65,65,62},
 ['P']={127,9,9,9,6}, ['R']={127,9,25,41,70}, ['S']={38,73,73,73,50},
 ['T']={1,1,127,1,1}, ['U']={63,64,64,64,63}, ['.']={0,96,96,0,0},
 ['%']={35,19,8,100,98}, ['*']={6,9,9,6,0}
};

// מציירים מהנקודה הנתונה ביחס לפינה השמאלית העליונה. הגדלה פי שניים הופכת כל פיקסל לריבוע של ארבעה.
static void label(int x, int y, int scale, const char *str)
{
    for (; *str && x+5*scale <= 128; ++str, x+=6*scale) {
        const uint8_t *g = glyphs[(unsigned char)*str & 127];
        // החלוקה בגורם ההגדלה מחזירה למיקום המקורי בתו. בחירת הבית במסך נעשית לפי קבוצת השורות והעמודה.
        for (int i=0; i<5*scale; ++i)
            for (int j=0; j<7*scale && y+j<64; ++j)
                if (g[i/scale] & (1 << (j/scale)))
                    frame[1+128*((y+j)/8)+x+i] |= 1 << ((y+j)%8);
    }
}

esp_err_t display_init(void)
{
    // בלוח שנבדק, אפס בפין 36 מפעיל מתח למסך. אחרי התייצבות המתח משחררים את האיפוס בפין 21.
    gpio_config_t pins = {.pin_bit_mask=(1ULL<<36)|(1ULL<<21), .mode=GPIO_MODE_OUTPUT};
    CHECK(gpio_config(&pins));
    CHECK(gpio_set_level(GPIO_NUM_36, 0)); // V4 peripheral supply
    vTaskDelay(pdMS_TO_TICKS(100));
    CHECK(gpio_set_level(GPIO_NUM_21, 1)); // release reset
    vTaskDelay(pdMS_TO_TICKS(50));
    // בתקשורת I2C פין 17 מעביר נתונים ופין 18 מספק את השעון. בודקים שהמסך עונה בכתובת 0x3C.
    i2c_master_bus_handle_t bus;
    i2c_master_bus_config_t cfg = {
        .i2c_port=I2C_NUM_0, .sda_io_num=GPIO_NUM_17, .scl_io_num=GPIO_NUM_18,
        .clk_source=I2C_CLK_SRC_DEFAULT, .glitch_ignore_cnt=7, .flags.enable_internal_pullup=true
    };
    CHECK(i2c_new_master_bus(&cfg, &bus));
    i2c_device_config_t dev = {.device_address=0x3c, .scl_speed_hz=400000};
    CHECK(i2c_master_probe(bus, dev.device_address, 100));
    CHECK(i2c_master_bus_add_device(bus, &dev, &screen));
    // רצף פקודות לאתחול המסך. מתחילים בכיבוי התצוגה, מגדירים גובה, כיוון וניגודיות ומדליקים מחדש.
    const uint8_t init[] = {0,0xae,0xd5,0x80,0xa8,63,0xd3,0,0x40,0x8d,0x14,
        0x20,0,0xa1,0xc8,0xda,0x12,0x81,0x80,0xd9,0xf1,0xdb,0x40,0xa4,0xa6,0xaf};
    CHECK(i2c_master_transmit(screen, init, sizeof init, 100));
    return ESP_OK;
}

esp_err_t display_sample(const sample_t *s)
{
    // מנקים את התמונה הקודמת כדי שספרות ישנות לא יישארו במסך. בית הבקרה 0x40 מציין נתוני תמונה.
    memset(frame, 0, sizeof frame);
    frame[0]=0x40;
    // בקריאה חריגה האזהרה מחליפה את המזהה. אם הקריאה נכשלה, נצייר הודעת שגיאה במקום המספרים.
    if (s->status == ESP_OK && s->out_of_range) {
        label(28,1,1,"OUT OF RANGE");
    } else {
        label(4,1,1,"NODE");
        label(52,1,1,s->origin.text);
    }
    // מציירים קו הפרדה מתחת לכותרת. הערך 4 מדליק את הביט השלישי בכל עמודה.
    for (int x=4; x<124; ++x) frame[129+x]=4;
    if (s->status == ESP_OK) {
        // מציגים ספרה אחת אחרי הנקודה. שני סימני אחוז במחרוזת העיצוב מדפיסים סימן אחוז אחד.
        char value[16];
        label(4,22,1,"TEMP");
        snprintf(value,sizeof value,"%.1f*C",s->celsius);
        label(42,18,2,value);
        label(4,47,1,"HUM");
        snprintf(value,sizeof value,"%.1f%%",s->humidity_pct);
        label(42,43,2,value);
    } else {
        label(28,21,2,"SENSOR");
        label(34,43,2,"ERROR");
    }
    // מגדירים חלון כתיבה לכל 128 העמודות ושמונה קבוצות השורות, ואז שולחים את התמונה המלאה.
    const uint8_t window[]={0,0x21,0,127,0x22,0,7};
    CHECK(i2c_master_transmit(screen,window,sizeof window,100));
    return i2c_master_transmit(screen,frame,sizeof frame,150);
}
