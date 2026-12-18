#include "controls.h"
#include "stm32f4xx.h"

typedef struct {
    GPIO_TypeDef *port;
    uint8_t number;
} Pin;

/* NUCLEO-F429ZI Arduino-header labels, from D2 to D7. */
static const Pin outputs[LAB2_LED_COUNT] = {
    {GPIOF, 15}, {GPIOE, 13}, {GPIOF, 14},
    {GPIOE, 11}, {GPIOE, 9}, {GPIOF, 13}
};
static const Pin b1 = {GPIOC, 13};
static const Pin b2 = {GPIOF, 12}; /* D8 */
static const uint32_t button_lines = (1U << 13) | (1U << 12);
static Controls controls;
/* These volatile globals are read by MCUViewer through SWD, without printf. */
volatile bool g_led1_on, g_led2_on, g_led3_on;
volatile bool g_led4_on, g_led5_on, g_led6_on;
volatile bool g_steady_mode;
volatile bool g_external_ready;
volatile uint32_t g_selected_led;
volatile uint32_t g_frequency_index;
volatile uint32_t g_tick_ms;
volatile float g_frequency_hz;
static volatile uint8_t watch_mask = 3;
static uint8_t displayed;

static void configure_clock(void)
{
    RCC->CR |= RCC_CR_HSION;
    while (!(RCC->CR & RCC_CR_HSIRDY)) {}
    RCC->CFGR &= ~RCC_CFGR_SW;
    while ((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_HSI) {}
    RCC->CFGR &= ~(RCC_CFGR_HPRE | RCC_CFGR_PPRE1 | RCC_CFGR_PPRE2);
    SystemCoreClockUpdate();
}

static void set_gpio_mode(Pin pin, uint32_t mode, uint32_t pull)
{
    const unsigned shift = 2U * pin.number;
    pin.port->PUPDR = (pin.port->PUPDR & ~(3U << shift)) | (pull << shift);
    pin.port->MODER = (pin.port->MODER & ~(3U << shift)) | (mode << shift);
}

static bool read_high(Pin pin)
{
    return (pin.port->IDR & (1U << pin.number)) != 0;
}

static void show_leds(uint8_t requested)
{
    if (requested == displayed) {
        return;
    }
    for (unsigned i = 0; i < LAB2_LED_COUNT; ++i) {
        if (displayed & (1U << i)) {
            Pin pin = outputs[i];
            pin.port->BSRR = 1U << (pin.number + 16U);
        }
    }
    for (unsigned i = 0; i < LAB2_LED_COUNT; ++i) {
        if (requested & (1U << i)) {
            Pin pin = outputs[i];
            pin.port->BSRR = 1U << pin.number;
        }
    }
    displayed = requested;
}

static void configure_gpio_and_interrupts(void)
{
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOCEN | RCC_AHB1ENR_GPIOEEN | RCC_AHB1ENR_GPIOFEN;
    (void)RCC->AHB1ENR;
    for (unsigned i = 0; i < LAB2_LED_COUNT; ++i) {
        Pin pin = outputs[i];
        pin.port->BSRR = 1U << (pin.number + 16U);
        pin.port->OTYPER &= ~(1U << pin.number);
        set_gpio_mode(pin, 1, 0);
    }
    set_gpio_mode(b1, 0, 0); /* Board has a pull-down. */
    set_gpio_mode(b2, 0, 1); /* Pull-up also supports a contact to ground. */

    RCC->APB2ENR |= RCC_APB2ENR_SYSCFGEN;
    (void)RCC->APB2ENR;
    SYSCFG->EXTICR[3] = (SYSCFG->EXTICR[3] & ~0xffU) | 0x25U; /* PC13, PF12 */
    EXTI->RTSR |= button_lines;
    EXTI->FTSR |= button_lines;
    EXTI->PR = button_lines;
    EXTI->IMR |= button_lines;
    NVIC_SetPriority(EXTI15_10_IRQn, 5);
    NVIC_EnableIRQ(EXTI15_10_IRQn);
}

void EXTI15_10_IRQHandler(void)
{
    const uint32_t pending = EXTI->PR & button_lines;
    EXTI->PR = pending;
    if (pending & (1U << 13)) {
        watch_mask |= 1U;
    }
    if (pending & (1U << 12)) {
        watch_mask |= 2U;
    }
}

static void update_viewer_variables(void)
{
    static const float frequencies[3] = {0.2f, 0.8f, 1.3f};
    g_led1_on = (displayed & (1U << 0)) != 0U;
    g_led2_on = (displayed & (1U << 1)) != 0U;
    g_led3_on = (displayed & (1U << 2)) != 0U;
    g_led4_on = (displayed & (1U << 3)) != 0U;
    g_led5_on = (displayed & (1U << 4)) != 0U;
    g_led6_on = (displayed & (1U << 5)) != 0U;
    g_steady_mode = controls.steady;
    g_external_ready = controls.external_ready;
    g_selected_led = (uint32_t)controls.selected + 1U;
    g_frequency_index = controls.frequency;
    g_frequency_hz = frequencies[controls.frequency];
    g_tick_ms = controls.tick_ms;
}

void SysTick_Handler(void)
{
    watch_mask = controls_tick(&controls, read_high(b1), read_high(b2), watch_mask);
    show_leds(controls_led_mask(&controls));
    update_viewer_variables();
}

int main(void)
{
    __disable_irq();
    configure_clock();
    configure_gpio_and_interrupts();
    controls_init(&controls);
    show_leds(controls_led_mask(&controls));
    update_viewer_variables();
    if (SysTick_Config(SystemCoreClock / 1000U) != 0U) {
        for (;;) {}
    }
    /* Equal preemption priority keeps watch_mask updates atomic between ISRs. */
    NVIC_SetPriority(SysTick_IRQn, 5);
    __enable_irq();
    for (;;) {
        /* Keep SRAM readable by live SWD polling on this board/probe.
         * LED timing and button handling still run exclusively in the ISRs. */
        __NOP();
    }
}
