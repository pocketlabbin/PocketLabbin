#pragma once
#include "pins.hpp"
#include <driver/gpio.h>

#if !defined(CONFIG_IDF_TARGET_ESP32S3) || defined(BOARD_HAS_PSRAM)
#error Requires the B1 ESP32-S3 MINI-1-N8 without PSRAM
#endif

// Preload inactive levels before enabling outputs. Reset still needs external pulls.
inline bool holdInactive() {
    bool ok = true;
    auto hold = [&](unsigned pin, unsigned level) {
        auto io = static_cast<gpio_num_t>(pin);
        gpio_config_t config{};
        config.pin_bit_mask=1ULL<<pin;
        config.mode=GPIO_MODE_OUTPUT;
        if (gpio_set_level(io,level) != ESP_OK ||
            gpio_config(&config) != ESP_OK) ok = false;
    };
    hold(pins::DOCK_EN,0);
    hold(pins::IR_TX,0);
    hold(pins::PIEZO,0);
    hold(pins::LCD_BL,0);
    hold(pins::KEY_BL,0);
    hold(pins::CC1101_CS,1);
    hold(pins::LCD_CS,1);
    return ok;
}
