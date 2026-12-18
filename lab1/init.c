#include "init.h"

enum {
    LED_GREEN_PIN = 0,
    LED_BLUE_PIN = 7,
    LED_RED_PIN = 14,
    BUTTON1_PIN = 13,
    BUTTON2_PIN = 3
};

static void GreenLED_Init_DirectMemory(void)
{
    volatile uint32_t *const rcc_ahb1enr = (volatile uint32_t *)0x40023830UL;
    volatile uint32_t *const moder = (volatile uint32_t *)0x40020400UL;
    volatile uint32_t *const otyper = (volatile uint32_t *)0x40020404UL;
    volatile uint32_t *const ospeedr = (volatile uint32_t *)0x40020408UL;
    volatile uint32_t *const pupdr = (volatile uint32_t *)0x4002040CUL;

    *rcc_ahb1enr |= 1UL << 1;
    *moder = (*moder & ~(3UL << (LED_GREEN_PIN * 2))) |
             (1UL << (LED_GREEN_PIN * 2));
    *otyper &= ~(1UL << LED_GREEN_PIN);
    *ospeedr = (*ospeedr & ~(3UL << (LED_GREEN_PIN * 2))) |
               (1UL << (LED_GREEN_PIN * 2));
    *pupdr &= ~(3UL << (LED_GREEN_PIN * 2));
}

static void BlueLED_Init_CustomMacros(void)
{
    LAB_RCC_AHB1ENR |= 1UL << 1;
    LAB_MODIFY_REG(LAB_GPIOB_MODER, 3UL << (LED_BLUE_PIN * 2),
                   1UL << (LED_BLUE_PIN * 2));
    LAB_MODIFY_REG(LAB_GPIOB_OTYPER, 1UL << LED_BLUE_PIN, 0UL);
    LAB_MODIFY_REG(LAB_GPIOB_OSPEEDR, 3UL << (LED_BLUE_PIN * 2),
                   1UL << (LED_BLUE_PIN * 2));
    LAB_MODIFY_REG(LAB_GPIOB_PUPDR, 3UL << (LED_BLUE_PIN * 2), 0UL);
}

static void RedLED_Init_CMSIS(void)
{
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOBEN;
    GPIOB->MODER = (GPIOB->MODER & ~(3UL << (LED_RED_PIN * 2))) |
                   (1UL << (LED_RED_PIN * 2));
    GPIOB->OTYPER &= ~(1UL << LED_RED_PIN);
    GPIOB->OSPEEDR = (GPIOB->OSPEEDR & ~(3UL << (LED_RED_PIN * 2))) |
                      (1UL << (LED_RED_PIN * 2));
    GPIOB->PUPDR &= ~(3UL << (LED_RED_PIN * 2));
}

static void Buttons_Init_CMSIS(void)
{
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN | RCC_AHB1ENR_GPIOCEN;
    __DSB();

    /* PC13: штатная USER-кнопка, активный высокий уровень. */
    GPIOC->MODER &= ~(3UL << (BUTTON1_PIN * 2));
    GPIOC->PUPDR &= ~(3UL << (BUTTON1_PIN * 2));

    /* PA3 / CN9 A0: S output of the three-pin button module.
     * Different modules use opposite active levels. main.c records the
     * idle level after reset and treats any stable change as a press. */
    GPIOA->MODER &= ~(3UL << (BUTTON2_PIN * 2));
    GPIOA->PUPDR = (GPIOA->PUPDR & ~(3UL << (BUTTON2_PIN * 2))) |
                   (1UL << (BUTTON2_PIN * 2));
}

void GPIO_Init(void)
{
    GreenLED_Init_DirectMemory();
    BlueLED_Init_CustomMacros();
    RedLED_Init_CMSIS();
    Buttons_Init_CMSIS();

    LEDs_Write(0UL);
}

void LEDs_Write(uint32_t mask)
{
    volatile uint32_t *const gpiob_bsrr = (volatile uint32_t *)0x40020418UL;

    *gpiob_bsrr = ((mask & (1UL << 0)) != 0UL)
                      ? (1UL << LED_GREEN_PIN)
                      : (1UL << (LED_GREEN_PIN + 16));

    if ((mask & (1UL << 1)) != 0UL) {
        BLUE_LED_ON();
    } else {
        BLUE_LED_OFF();
    }

    GPIOB->BSRR = ((mask & (1UL << 2)) != 0UL)
                      ? (1UL << LED_RED_PIN)
                      : (1UL << (LED_RED_PIN + 16));
}

bool Button1_Read(void)
{
    return (GPIOC->IDR & (1UL << BUTTON1_PIN)) != 0UL;
}

bool Button2_Level(void)
{
    return (GPIOA->IDR & (1UL << BUTTON2_PIN)) != 0UL;
}
