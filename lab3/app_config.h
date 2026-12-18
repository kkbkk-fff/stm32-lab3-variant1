#ifndef APP_CONFIG_H
#define APP_CONFIG_H

#include <stdint.h>

/* Engineering defaults: the task sheet gives no numerical frequency limits. */
#define APP_CORE_HZ              16000000U
#define APP_TIMER_TICK_HZ        1000U
#define APP_ADC_MAX              4095U
#define APP_MIN_MILLIHZ          500U
#define APP_MAX_MILLIHZ          5000U
#define APP_FIXED_MILLIHZ        2000U
#define APP_ADC_SAMPLE_MS        20U
#define APP_BUTTON_DEBOUNCE_MS   30U
#define APP_ADC_TIMEOUT_MS       5U

#if APP_MIN_MILLIHZ == 0 || APP_MAX_MILLIHZ < APP_MIN_MILLIHZ
#error Invalid manual frequency range
#endif
#if APP_MAX_MILLIHZ > 500000 || APP_FIXED_MILLIHZ == 0 || APP_FIXED_MILLIHZ > 500000
#error Frequency must give at least one 1-ms timer tick per half period
#endif

static inline uint32_t app_frequency_from_adc(uint32_t adc)
{
    if (adc > APP_ADC_MAX) adc = APP_ADC_MAX;
    return APP_MIN_MILLIHZ + (uint32_t)
        (((uint64_t)adc * (APP_MAX_MILLIHZ - APP_MIN_MILLIHZ)
          + APP_ADC_MAX / 2U) / APP_ADC_MAX);
}

static inline uint32_t app_reload_from_frequency(uint32_t millihz)
{
    /* LED full frequency is half the interrupt frequency: toggle twice/cycle. */
    uint32_t ticks = (uint32_t)
        (((uint64_t)APP_TIMER_TICK_HZ * 500U + millihz / 2U) / millihz);
    if (ticks == 0U) ticks = 1U;
    return ticks - 1U;
}

#endif
