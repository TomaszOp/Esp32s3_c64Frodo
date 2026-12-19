#pragma once
#include <stdint.h>
typedef int gpio_num_t;
enum { GPIO_MODE_INPUT=1, GPIO_PULLUP_ENABLE=1, GPIO_PULLDOWN_DISABLE=0, GPIO_INTR_DISABLE=0 };
struct gpio_config_t { uint64_t pin_bit_mask; int mode, pull_up_en, pull_down_en, intr_type; };
static inline int gpio_config(const gpio_config_t*) { return 0; }
static inline int gpio_get_level(gpio_num_t) { return 1; }
