#include "init.h"

#define LED_TOTAL 3UL
#define DEBOUNCE_MS 25UL
#define BUTTON2_SETTLE_MS 100UL

/* Переменные доступны для наблюдения в STMViewer. */
volatile uint32_t g_millis = 0UL;
volatile uint32_t g_led_position = 0UL;
volatile uint32_t g_led_count = 1UL;
volatile uint32_t g_led_mask = 1UL;
volatile uint32_t g_three_leds_on = 1UL;
volatile uint32_t g_led_green = 1UL;
volatile uint32_t g_led_blue = 0UL;
volatile uint32_t g_led_red = 0UL;
volatile uint32_t g_last_button = 0UL;
volatile uint32_t g_event_counter = 0UL;
volatile uint32_t g_button1_pressed = 0UL;
volatile uint32_t g_button2_pressed = 0UL;
volatile uint32_t g_button2_idle_level = 0UL;

typedef struct {
    bool stable;
    bool candidate;
    uint32_t candidate_since;
} debounce_t;

void SysTick_Handler(void)
{
    ++g_millis;
}

static bool Button_PressedEvent(debounce_t *state, bool raw, uint32_t now)
{
    if (raw != state->candidate) {
        state->candidate = raw;
        state->candidate_since = now;
    }

    if ((state->candidate != state->stable) &&
        ((uint32_t)(now - state->candidate_since) >= DEBOUNCE_MS)) {
        state->stable = state->candidate;
        return state->stable;
    }

    return false;
}

static uint32_t MakeLEDMask(uint32_t first, uint32_t count)
{
    uint32_t mask = 0UL;

    for (uint32_t i = 0UL; i < count; ++i) {
        mask |= 1UL << ((first + i) % LED_TOTAL);
    }

    return mask;
}

static void UpdateLEDs(void)
{
    if ((g_led_count == LED_TOTAL) && (g_three_leds_on == 0UL)) {
        g_led_mask = 0UL;
    } else {
        g_led_mask = MakeLEDMask(g_led_position, g_led_count);
    }

    g_led_green = ((g_led_mask & (1UL << 0)) != 0UL) ? 1UL : 0UL;
    g_led_blue = ((g_led_mask & (1UL << 1)) != 0UL) ? 1UL : 0UL;
    g_led_red = ((g_led_mask & (1UL << 2)) != 0UL) ? 1UL : 0UL;
    LEDs_Write(g_led_mask);
}

int main(void)
{
    debounce_t button1 = {false, false, 0UL};
    debounce_t button2 = {false, false, 0UL};
    uint32_t last_poll = 0UL;

    GPIO_Init();
    UpdateLEDs();

    if (SysTick_Config(SystemCoreClock / 1000UL) != 0UL) {
        while (1) {
            /* Ошибка настройки SysTick. */
        }
    }

    /* Allow the external module output to settle, then remember its idle
     * polarity. Do not hold button 2 during this short startup interval. */
    while (g_millis < BUTTON2_SETTLE_MS) {
    }
    g_button2_idle_level = Button2_Level() ? 1UL : 0UL;

    while (1) {
        const uint32_t now = g_millis;

        if (now == last_poll) {
            continue;
        }
        last_poll = now;

        const bool button1_raw = Button1_Read();
        const bool button2_raw =
            Button2_Level() != (g_button2_idle_level != 0UL);
        g_button1_pressed = button1_raw ? 1UL : 0UL;
        g_button2_pressed = button2_raw ? 1UL : 0UL;

        if (Button_PressedEvent(&button1, button1_raw, now)) {
            if (g_led_count == LED_TOTAL) {
                /* Three-LED mode: all on -> all off -> all on. */
                g_three_leds_on ^= 1UL;
            } else if (g_led_count == 2UL) {
                /* Two-LED mode: use the press time to choose another pair. */
                const uint32_t step = 1UL + ((now ^ g_event_counter) & 1UL);
                g_led_position = (g_led_position + step) % LED_TOTAL;
            } else {
                /* One-LED mode: light the next LED and turn the old one off. */
                g_led_position = (g_led_position + 1UL) % LED_TOTAL;
            }
            g_last_button = 1UL;
            ++g_event_counter;
            UpdateLEDs();
        }

        if (Button_PressedEvent(&button2, button2_raw, now)) {
            /* Button 2 selects 1 -> 2 -> 3 -> 1 simultaneously lit LEDs. */
            g_led_count = (g_led_count % LED_TOTAL) + 1UL;
            g_three_leds_on = 1UL;
            g_last_button = 2UL;
            ++g_event_counter;
            UpdateLEDs();
        }
    }
}
