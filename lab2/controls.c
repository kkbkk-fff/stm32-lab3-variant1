#include "controls.h"

enum {
    DEBOUNCE_MS = 20,
    LONG_PRESS_MS = 2000,
    EXTERNAL_SETTLE_MS = 100,
    PHASE_LIMIT = 10000
};

/* Each complete flash consists of two output changes. */
static const uint8_t half_cycle_steps[] = {4, 16, 26};

static void restart_light(Controls *state)
{
    state->blink_phase = 0;
    state->illuminated = true;
}

void controls_init(Controls *state)
{
    *state = (Controls){.illuminated = true};
}

static void toggle_mode(Controls *state)
{
    state->steady = !state->steady;
    restart_light(state);
}

static bool sample(Controls *state, unsigned index, bool pressed)
{
    Button *button = &state->buttons[index];
    const uint32_t now = state->tick_ms;
    if (pressed != button->candidate) {
        button->candidate = pressed;
        button->changed_at = now;
    }
    if (now - button->changed_at < DEBOUNCE_MS) {
        return true;
    }

    if (pressed != button->stable) {
        button->stable = pressed;
        if (pressed) {
            button->pressed_at = button->changed_at;
            button->long_action_done = false;
            if (index == 0) {
                state->selected = (uint8_t)((state->selected + 1U) % LAB2_LED_COUNT);
                restart_light(state);
            }
        } else if (index == 1 && !button->long_action_done) {
            /* Use the release edge, not the end of its debounce interval. */
            if (button->changed_at - button->pressed_at >= LONG_PRESS_MS) {
                toggle_mode(state);
            } else {
                state->frequency = (uint8_t)((state->frequency + 1U) % 3U);
                if (!state->steady) {
                    restart_light(state);
                }
            }
        }
    }
    if (index == 1 && pressed && !button->long_action_done &&
        now - button->pressed_at >= LONG_PRESS_MS) {
        button->long_action_done = true;
        toggle_mode(state);
    }

    /* EXTI will rearm sampling for subsequent release/press edges. */
    return index == 1 && pressed && !button->long_action_done;
}

uint8_t controls_tick(Controls *state, bool user_high, bool external_high, uint8_t watch_mask)
{
    ++state->tick_ms;
    if (!state->steady) {
        state->blink_phase += half_cycle_steps[state->frequency];
        if (state->blink_phase >= PHASE_LIMIT) {
            state->blink_phase -= PHASE_LIMIT;
            state->illuminated = !state->illuminated;
        }
    }
    if ((watch_mask & 1U) && !sample(state, 0, user_high)) {
        watch_mask &= (uint8_t)~1U;
    }
    if (state->tick_ms == EXTERNAL_SETTLE_MS && !state->external_ready) {
        state->external_idle_high = external_high;
        state->external_ready = true;
    }
    if (state->external_ready && (watch_mask & 2U) &&
        !sample(state, 1, external_high != state->external_idle_high)) {
        watch_mask &= (uint8_t)~2U;
    }
    return watch_mask;
}

uint8_t controls_led_mask(const Controls *state)
{
    return (uint8_t)(state->illuminated ? 1U << state->selected : 0U);
}
