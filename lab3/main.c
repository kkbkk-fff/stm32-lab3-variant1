#include <stdbool.h>
#include <stdint.h>
#include "stm32f4xx.h"
#include "app_config.h"

enum {
    GREEN = 1U << 0, BLUE = 1U << 7, RED = 1U << 14,
    BUTTON = 1U << 13
};

/* Stable, externally visible symbols for MCUViewer. Values are software states. */
volatile uint32_t g_milliseconds;
volatile uint32_t g_adc_raw;
volatile uint32_t g_manual_frequency_millihz;
volatile uint32_t g_target_frequency_millihz;
volatile uint32_t g_target_arr;
volatile uint8_t g_fixed_mode;
volatile uint8_t g_signal_on;
volatile uint8_t g_manual_led;
volatile uint8_t g_fixed_led;
volatile uint32_t g_button_events;
volatile uint32_t g_timer_interrupts;
volatile uint32_t g_fault; /* 0=normal, 1=ADC timeout, 2=clock/SysTick error */

void SysTick_Handler(void)
{
    ++g_milliseconds;
}

void TIM2_IRQHandler(void)
{
    if ((TIM2->SR & TIM_SR_UIF) != 0U) {
        TIM2->SR = 0U; /* TIM2 is used solely for update interrupts. */
        g_signal_on ^= 1U;
        GPIOB->BSRR = g_signal_on ? GREEN : (GREEN << 16);
        ++g_timer_interrupts;
    }
}

static void clock_init(void)
{
    RCC->CR |= RCC_CR_HSION;
    while ((RCC->CR & RCC_CR_HSIRDY) == 0U) { }
    RCC->CFGR &= ~RCC_CFGR_SW; /* Select HSI before modifying prescalers. */
    while ((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_HSI) { }
    RCC->CFGR &= ~(RCC_CFGR_HPRE | RCC_CFGR_PPRE1 | RCC_CFGR_PPRE2);
    SystemCoreClockUpdate(); /* HCLK=PCLK1=PCLK2=16 MHz. */
}

static void gpio_adc_init(void)
{
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN | RCC_AHB1ENR_GPIOBEN
                 | RCC_AHB1ENR_GPIOCEN;
    (void)RCC->AHB1ENR;
    GPIOB->BSRR = (GREEN | BLUE | RED) << 16;
    const uint32_t fields = (3U << 0) | (3U << 14) | (3U << 28);
    GPIOB->MODER = (GPIOB->MODER & ~fields)
                  | (1U << 0) | (1U << 14) | (1U << 28);
    GPIOB->OTYPER &= ~(GREEN | BLUE | RED);
    GPIOB->PUPDR &= ~fields;
    GPIOB->OSPEEDR &= ~fields;
    GPIOC->MODER &= ~(3U << 26); /* B1 USER: PC13, active high. */
    GPIOC->PUPDR &= ~(3U << 26); /* Board provides its bias circuitry. */
    GPIOA->MODER |= 3U << 6;    /* CN9 A0=PA3=ADC1_IN3. */
    GPIOA->PUPDR &= ~(3U << 6);

    RCC->APB2ENR |= RCC_APB2ENR_ADC1EN;
    (void)RCC->APB2ENR;
    RCC->APB2RSTR |= RCC_APB2RSTR_ADCRST;
    RCC->APB2RSTR &= ~RCC_APB2RSTR_ADCRST;
    ADC->CCR &= ~ADC_CCR_ADCPRE; /* PCLK2/2 = 8 MHz ADC clock. */
    ADC1->CR1 = 0U;            /* 12 bits, one channel. */
    ADC1->CR2 = 0U;            /* Single conversion, right aligned. */
    ADC1->SQR1 = 0U;
    ADC1->SQR3 = 3U;
    ADC1->SMPR2 = 7U << 9;     /* IN3: 480 cycles for potentiometer settling. */
    ADC1->CR2 = ADC_CR2_ADON;
}

static void show_mode(void)
{
    g_manual_led = g_fixed_mode == 0U ? 1U : 0U;
    g_fixed_led = g_fixed_mode;
    GPIOB->BSRR = g_fixed_mode ? RED | (BLUE << 16)
                              : BLUE | (RED << 16);
}

static void stop_on_fault(uint32_t reason)
{
    __disable_irq();
    g_fault = reason;
    TIM2->CR1 &= ~TIM_CR1_CEN;
    g_signal_on = g_manual_led = g_fixed_led = 0U;
    GPIOB->BSRR = (GREEN | BLUE | RED) << 16;
    /* Fault reason stays visible in SRAM; normal mode LEDs are both off. */
    for (;;) { __NOP(); }
}

static uint32_t adc_read(void)
{
    ADC1->SR = 0U;
    const uint32_t began = g_milliseconds;
    ADC1->CR2 |= ADC_CR2_SWSTART;
    while ((ADC1->SR & ADC_SR_EOC) == 0U) {
        if (g_milliseconds - began >= APP_ADC_TIMEOUT_MS) stop_on_fault(1U);
    }
    return ADC1->DR & APP_ADC_MAX;
}

static void request_frequency(uint32_t millihz, bool restart)
{
    const uint32_t reload = app_reload_from_frequency(millihz);
    const uint32_t mask = __get_PRIMASK();
    __disable_irq();
    g_target_frequency_millihz = millihz;
    g_target_arr = reload;
    TIM2->ARR = reload; /* ARPE: latch on next update; no truncated half pulse. */
    if (restart) {
        TIM2->CR1 &= ~TIM_CR1_CEN;
        TIM2->CNT = 0U;
        TIM2->EGR = TIM_EGR_UG;
        TIM2->SR = 0U;
        NVIC_ClearPendingIRQ(TIM2_IRQn);
        g_signal_on = 0U;
        GPIOB->BSRR = GREEN << 16;
        TIM2->CR1 |= TIM_CR1_CEN;
    }
    __set_PRIMASK(mask);
}

static void timer_init(uint32_t millihz)
{
    RCC->APB1ENR |= RCC_APB1ENR_TIM2EN;
    (void)RCC->APB1ENR;
    RCC->APB1RSTR |= RCC_APB1RSTR_TIM2RST;
    RCC->APB1RSTR &= ~RCC_APB1RSTR_TIM2RST;
    TIM2->CR1 = TIM_CR1_ARPE;
    TIM2->PSC = APP_CORE_HZ / APP_TIMER_TICK_HZ - 1U;
    NVIC_SetPriority(TIM2_IRQn, 2U);
    TIM2->DIER = TIM_DIER_UIE;
    request_frequency(millihz, true);
    NVIC_EnableIRQ(TIM2_IRQn);
}

int main(void)
{
    clock_init();
    gpio_adc_init();
    if (SystemCoreClock != APP_CORE_HZ || SysTick_Config(APP_CORE_HZ / 1000U)) {
        stop_on_fault(2U);
    }
    NVIC_SetPriority(SysTick_IRQn, 1U);
    while (g_milliseconds < 2U) { __NOP(); } /* ADC startup margin. */
    g_adc_raw = adc_read();
    g_manual_frequency_millihz = app_frequency_from_adc(g_adc_raw);
    show_mode();
    timer_init(g_manual_frequency_millihz);

    bool stable = (GPIOC->IDR & BUTTON) != 0U;
    bool candidate = stable;
    uint32_t changed_at = g_milliseconds;
    uint32_t sampled_at = g_milliseconds;
    for (;;) {
        const uint32_t now = g_milliseconds;
        const bool raw = (GPIOC->IDR & BUTTON) != 0U;
        if (raw != candidate) {
            candidate = raw;
            changed_at = now;
        }
        if (candidate != stable && now - changed_at >= APP_BUTTON_DEBOUNCE_MS) {
            stable = candidate;
            if (stable) {
                g_fixed_mode ^= 1U;
                ++g_button_events;
                show_mode();
                /* Get the current knob position when returning to manual mode. */
                g_adc_raw = adc_read();
                g_manual_frequency_millihz = app_frequency_from_adc(g_adc_raw);
                request_frequency(g_fixed_mode ? APP_FIXED_MILLIHZ
                                               : g_manual_frequency_millihz, true);
                sampled_at = now;
            }
        }
        if (now - sampled_at >= APP_ADC_SAMPLE_MS) {
            sampled_at = now;
            g_adc_raw = adc_read();
            g_manual_frequency_millihz = app_frequency_from_adc(g_adc_raw);
            if (!g_fixed_mode) request_frequency(g_manual_frequency_millihz, false);
        }
        /* Keep running: avoids the SWD/SRAM observation issue seen with WFI. */
        __NOP();
    }
}
