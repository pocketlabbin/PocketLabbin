#pragma once
#include <esp_mac.h>
using gpio_num_t=unsigned;
constexpr int GPIO_MODE_OUTPUT=2;
extern "C" int gpio_set_level(unsigned,unsigned), gpio_set_direction(unsigned,unsigned);
struct gpio_config_t { unsigned long long pin_bit_mask; unsigned mode; };
inline int gpio_config(const gpio_config_t *config) {
    return gpio_set_direction(__builtin_ctzll(config->pin_bit_mask),config->mode);
}
