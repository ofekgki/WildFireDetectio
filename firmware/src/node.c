#include "node.h"
#include "esp_mac.h"
#include <stdio.h>

esp_err_t node_id_read(node_id_t *id)
{
    if (!id) return ESP_ERR_INVALID_ARG;
    uint8_t mac[6];
    // קוראים את כתובת ה־MAC שצרובה במפעל ונשמרת גם אחרי כיבוי והדלקה.
    esp_err_t result = esp_efuse_mac_get_default(mac);
    if (result != ESP_OK) return result;
    // כל בית הופך לשתי ספרות הקסדצימליות. למשל הערך 10 נכתב 0A כדי לשמור על אורך קבוע.
    snprintf(id->text, sizeof(id->text), "%02X%02X%02X%02X%02X%02X",
             mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
    return ESP_OK;
}
