#ifndef CONTROLS_H
#define CONTROLS_H

#include <stdbool.h>
#include <stdint.h>

enum { LAB2_LED_COUNT = 6 };

typedef struct {
    uint32_t changed_at;
    uint32_t pressed_at;
    bool candidate;
    bool stable;
    bool long_action_done;
} Button;

typedef struct {
    Button buttons[2];
    uint32_t tick_ms;
    uint16_t blink_phase;
    uint8_t selected;
    uint8_t frequency;
    bool steady;
    bool illuminated;
    bool external_idle_high;
    bool external_ready;
} Controls;

void controls_init(Controls *state);
uint8_t controls_tick(Controls *state, bool user_high, bool external_high, uint8_t watch_mask);
uint8_t controls_led_mask(const Controls *state);

#endif
