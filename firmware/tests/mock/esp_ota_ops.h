#pragma once
constexpr unsigned ESP_PARTITION_SUBTYPE_APP_OTA_0=16, ESP_PARTITION_SUBTYPE_APP_OTA_1=17;
struct esp_partition_t { unsigned subtype; };
extern "C" unsigned slot();
inline const esp_partition_t *esp_ota_get_running_partition() {
    static esp_partition_t active;
    active.subtype=slot();
    return &active;
}
