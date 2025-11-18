/**
 * \brief GPIO driver implementation for STM32L476RG
 * \author TTC 2.0 Development Team
 * \version 2.0
 * \date 2025
 *
 * This file provides GPIO driver implementation for STM32L476RG, maintaining
 * compatibility with the existing TTC 2.0 GPIO API while mapping abstract
 * pin numbers to STM32 GPIO ports and pins.
 *
 * Pin Mapping Strategy:
 * - GPIO_PIN_0-15   → GPIOA (PA0-PA15)
 * - GPIO_PIN_16-31  → GPIOB (PB0-PB15)
 * - GPIO_PIN_32-47  → GPIOC (PC0-PC15)
 * - GPIO_PIN_48-63  → GPIOD (PD0-PD15)
 * - GPIO_PIN_64-69  → GPIOE (PE0-PE5)
 *
 * Not all pins are available on LQFP64 package. See pin mapping documentation.
 */

#include "gpio.h"
#include "stm32l4xx_hal.h"
#include <config/config.h>
#include <system/sys_log/sys_log.h>

/**
 * \brief GPIO pin to STM32 port/pin mapping structure
 */
typedef struct
{
    GPIO_TypeDef *port;     /**< STM32 GPIO port (GPIOA, GPIOB, etc.) */
    uint16_t pin;           /**< STM32 GPIO pin (GPIO_PIN_0 - GPIO_PIN_15) */
    bool available;         /**< Pin availability on LQFP64 package */
} gpio_pin_map_t;

/**
 * \brief Pin mapping table
 * Maps abstract GPIO_PIN_x to STM32 GPIO ports/pins
 */
static const gpio_pin_map_t gpio_pin_map[70] = {
    /* GPIO_PIN_0-15: Port A */
    {GPIOA, GPIO_PIN_0,  true},   /* PA0  - Available */
    {GPIOA, GPIO_PIN_1,  true},   /* PA1  - Available */
    {GPIOA, GPIO_PIN_2,  true},   /* PA2  - Available (USART2_TX) */
    {GPIOA, GPIO_PIN_3,  true},   /* PA3  - Available (USART2_RX) */
    {GPIOA, GPIO_PIN_4,  true},   /* PA4  - Available (SPI1_NSS/ADC1_IN9) */
    {GPIOA, GPIO_PIN_5,  true},   /* PA5  - Available (SPI1_SCK/ADC1_IN10) */
    {GPIOA, GPIO_PIN_6,  true},   /* PA6  - Available (SPI1_MISO/ADC1_IN11) */
    {GPIOA, GPIO_PIN_7,  true},   /* PA7  - Available (SPI1_MOSI/ADC1_IN12) */
    {GPIOA, GPIO_PIN_8,  true},   /* PA8  - Available (MCO) */
    {GPIOA, GPIO_PIN_9,  true},   /* PA9  - Available (USART1_TX) */
    {GPIOA, GPIO_PIN_10, true},   /* PA10 - Available (USART1_RX) */
    {GPIOA, GPIO_PIN_11, true},   /* PA11 - Available (USB_DM) */
    {GPIOA, GPIO_PIN_12, true},   /* PA12 - Available (USB_DP) */
    {GPIOA, GPIO_PIN_13, true},   /* PA13 - Available (SWDIO) */
    {GPIOA, GPIO_PIN_14, true},   /* PA14 - Available (SWCLK) */
    {GPIOA, GPIO_PIN_15, true},   /* PA15 - Available (SPI1_NSS/TIM2_CH1) */

    /* GPIO_PIN_16-31: Port B */
    {GPIOB, GPIO_PIN_0,  true},   /* PB0  - Available (ADC1_IN15) */
    {GPIOB, GPIO_PIN_1,  true},   /* PB1  - Available (ADC1_IN16) */
    {GPIOB, GPIO_PIN_2,  true},   /* PB2  - Available */
    {GPIOB, GPIO_PIN_3,  true},   /* PB3  - Available (SPI1_SCK/TIM2_CH2) */
    {GPIOB, GPIO_PIN_4,  true},   /* PB4  - Available (SPI1_MISO/TIM3_CH1) */
    {GPIOB, GPIO_PIN_5,  true},   /* PB5  - Available (SPI1_MOSI/TIM3_CH2) */
    {GPIOB, GPIO_PIN_6,  true},   /* PB6  - Available (I2C1_SCL/USART1_TX) */
    {GPIOB, GPIO_PIN_7,  true},   /* PB7  - Available (I2C1_SDA/USART1_RX) */
    {GPIOB, GPIO_PIN_8,  true},   /* PB8  - Available (I2C1_SCL/TIM4_CH3) */
    {GPIOB, GPIO_PIN_9,  true},   /* PB9  - Available (I2C1_SDA/TIM4_CH4) */
    {GPIOB, GPIO_PIN_10, true},   /* PB10 - Available (I2C2_SCL/USART3_TX) */
    {GPIOB, GPIO_PIN_11, true},   /* PB11 - Available (I2C2_SDA/USART3_RX) */
    {GPIOB, GPIO_PIN_12, true},   /* PB12 - Available (SPI2_NSS) */
    {GPIOB, GPIO_PIN_13, true},   /* PB13 - Available (SPI2_SCK) */
    {GPIOB, GPIO_PIN_14, true},   /* PB14 - Available (SPI2_MISO) */
    {GPIOB, GPIO_PIN_15, true},   /* PB15 - Available (SPI2_MOSI) */

    /* GPIO_PIN_32-47: Port C */
    {GPIOC, GPIO_PIN_0,  true},   /* PC0  - Available (ADC1_IN1) */
    {GPIOC, GPIO_PIN_1,  true},   /* PC1  - Available (ADC1_IN2) */
    {GPIOC, GPIO_PIN_2,  true},   /* PC2  - Available (ADC1_IN3) */
    {GPIOC, GPIO_PIN_3,  true},   /* PC3  - Available (ADC1_IN4) */
    {GPIOC, GPIO_PIN_4,  true},   /* PC4  - Available (ADC1_IN13) */
    {GPIOC, GPIO_PIN_5,  true},   /* PC5  - Available (ADC1_IN14) */
    {GPIOC, GPIO_PIN_6,  true},   /* PC6  - Available (TIM3_CH1) */
    {GPIOC, GPIO_PIN_7,  true},   /* PC7  - Available (TIM3_CH2) */
    {GPIOC, GPIO_PIN_8,  true},   /* PC8  - Available (TIM3_CH3) */
    {GPIOC, GPIO_PIN_9,  true},   /* PC9  - Available (TIM3_CH4) */
    {GPIOC, GPIO_PIN_10, true},   /* PC10 - Available (SPI3_SCK/USART3_TX) */
    {GPIOC, GPIO_PIN_11, true},   /* PC11 - Available (SPI3_MISO/USART3_RX) */
    {GPIOC, GPIO_PIN_12, true},   /* PC12 - Available (SPI3_MOSI) */
    {GPIOC, GPIO_PIN_13, true},   /* PC13 - Available (WKUP2) */
    {GPIOC, GPIO_PIN_14, true},   /* PC14 - Available (OSC32_IN) */
    {GPIOC, GPIO_PIN_15, true},   /* PC15 - Available (OSC32_OUT) */

    /* GPIO_PIN_48-63: Port D */
    {GPIOD, GPIO_PIN_0,  true},   /* PD0  - Available */
    {GPIOD, GPIO_PIN_1,  true},   /* PD1  - Available */
    {GPIOD, GPIO_PIN_2,  true},   /* PD2  - Available */
    {GPIOD, GPIO_PIN_3,  false},  /* PD3  - Not available on LQFP64 */
    {GPIOD, GPIO_PIN_4,  false},  /* PD4  - Not available on LQFP64 */
    {GPIOD, GPIO_PIN_5,  false},  /* PD5  - Not available on LQFP64 */
    {GPIOD, GPIO_PIN_6,  false},  /* PD6  - Not available on LQFP64 */
    {GPIOD, GPIO_PIN_7,  false},  /* PD7  - Not available on LQFP64 */
    {GPIOD, GPIO_PIN_8,  false},  /* PD8  - Not available on LQFP64 */
    {GPIOD, GPIO_PIN_9,  false},  /* PD9  - Not available on LQFP64 */
    {GPIOD, GPIO_PIN_10, false},  /* PD10 - Not available on LQFP64 */
    {GPIOD, GPIO_PIN_11, false},  /* PD11 - Not available on LQFP64 */
    {GPIOD, GPIO_PIN_12, false},  /* PD12 - Not available on LQFP64 */
    {GPIOD, GPIO_PIN_13, false},  /* PD13 - Not available on LQFP64 */
    {GPIOD, GPIO_PIN_14, false},  /* PD14 - Not available on LQFP64 */
    {GPIOD, GPIO_PIN_15, false},  /* PD15 - Not available on LQFP64 */

    /* GPIO_PIN_64-69: Port E */
    {GPIOE, GPIO_PIN_0,  true},   /* PE0  - Available */
    {GPIOE, GPIO_PIN_1,  true},   /* PE1  - Available */
    {GPIOE, GPIO_PIN_2,  true},   /* PE2  - Available */
    {GPIOE, GPIO_PIN_3,  true},   /* PE3  - Available */
    {GPIOE, GPIO_PIN_4,  true},   /* PE4  - Available */
    {GPIOE, GPIO_PIN_5,  true}    /* PE5  - Available */
};

/**
 * \brief Enable GPIO port clock
 */
static void gpio_enable_port_clock(GPIO_TypeDef *port)
{
    if (port == GPIOA)
    {
        __HAL_RCC_GPIOA_CLK_ENABLE();
    }
    else if (port == GPIOB)
    {
        __HAL_RCC_GPIOB_CLK_ENABLE();
    }
    else if (port == GPIOC)
    {
        __HAL_RCC_GPIOC_CLK_ENABLE();
    }
    else if (port == GPIOD)
    {
        __HAL_RCC_GPIOD_CLK_ENABLE();
    }
    else if (port == GPIOE)
    {
        __HAL_RCC_GPIOE_CLK_ENABLE();
    }
    else if (port == GPIOH)
    {
        __HAL_RCC_GPIOH_CLK_ENABLE();
    }
}

/**
 * \brief Initialize GPIO pin
 */
int gpio_init(gpio_pin_t pin, gpio_config_t config)
{
    if (pin >= 70)
    {
#if CONFIG_DRIVERS_DEBUG_ENABLED == 1
        sys_log_print_event_from_module(SYS_LOG_ERROR, GPIO_MODULE_NAME, "Invalid pin number!");
        sys_log_new_line();
#endif /* CONFIG_DRIVERS_DEBUG_ENABLED */
        return -1;
    }

    const gpio_pin_map_t *map = &gpio_pin_map[pin];

    if (!map->available)
    {
#if CONFIG_DRIVERS_DEBUG_ENABLED == 1
        sys_log_print_event_from_module(SYS_LOG_ERROR, GPIO_MODULE_NAME, "Pin not available on LQFP64!");
        sys_log_new_line();
#endif /* CONFIG_DRIVERS_DEBUG_ENABLED */
        return -1;
    }

    /* Enable GPIO port clock */
    gpio_enable_port_clock(map->port);

    /* Configure GPIO */
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    GPIO_InitStruct.Pin = map->pin;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;

    switch (config.mode)
    {
        case GPIO_MODE_OUTPUT:
            GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
            break;

        case GPIO_MODE_INPUT:
            GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
            break;

        default:
#if CONFIG_DRIVERS_DEBUG_ENABLED == 1
            sys_log_print_event_from_module(SYS_LOG_ERROR, GPIO_MODULE_NAME, "Invalid GPIO mode!");
            sys_log_new_line();
#endif /* CONFIG_DRIVERS_DEBUG_ENABLED */
            return -1;
    }

    HAL_GPIO_Init(map->port, &GPIO_InitStruct);

    return 0;
}

/**
 * \brief Set GPIO pin state
 */
int gpio_set_state(gpio_pin_t pin, bool state)
{
    if (pin >= 70)
    {
        return -1;
    }

    const gpio_pin_map_t *map = &gpio_pin_map[pin];

    if (!map->available)
    {
        return -1;
    }

    HAL_GPIO_WritePin(map->port, map->pin, state ? GPIO_PIN_SET : GPIO_PIN_RESET);

    return 0;
}

/**
 * \brief Get GPIO pin state
 */
int gpio_get_state(gpio_pin_t pin)
{
    if (pin >= 70)
    {
        return -1;
    }

    const gpio_pin_map_t *map = &gpio_pin_map[pin];

    if (!map->available)
    {
        return -1;
    }

    return (HAL_GPIO_ReadPin(map->port, map->pin) == GPIO_PIN_SET) ? GPIO_STATE_HIGH : GPIO_STATE_LOW;
}

/**
 * \brief Toggle GPIO pin
 */
int gpio_toggle(gpio_pin_t pin)
{
    if (pin >= 70)
    {
        return -1;
    }

    const gpio_pin_map_t *map = &gpio_pin_map[pin];

    if (!map->available)
    {
        return -1;
    }

    HAL_GPIO_TogglePin(map->port, map->pin);

    return 0;
}

/**
 * \brief Initialize MR (Manual Reset) pin for external watchdog
 *
 * This function initializes the watchdog MR pin as output HIGH to prevent
 * accidental resets during configuration. The pin is set HIGH before
 * configuring as output to avoid glitches.
 */
int gpio_init_mr_pin(gpio_pin_t mr_pin)
{
    if (mr_pin >= 70)
    {
#if CONFIG_DRIVERS_DEBUG_ENABLED == 1
        sys_log_print_event_from_module(SYS_LOG_ERROR, GPIO_MODULE_NAME, "Invalid MR pin number!");
        sys_log_new_line();
#endif /* CONFIG_DRIVERS_DEBUG_ENABLED */
        return -1;
    }

    const gpio_pin_map_t *map = &gpio_pin_map[mr_pin];

    if (!map->available)
    {
#if CONFIG_DRIVERS_DEBUG_ENABLED == 1
        sys_log_print_event_from_module(SYS_LOG_ERROR, GPIO_MODULE_NAME, "MR pin not available!");
        sys_log_new_line();
#endif /* CONFIG_DRIVERS_DEBUG_ENABLED */
        return -1;
    }

    /* Enable GPIO port clock */
    gpio_enable_port_clock(map->port);

    /* Set pin HIGH before configuring as output to avoid reset pulse */
    HAL_GPIO_WritePin(map->port, map->pin, GPIO_PIN_SET);

    /* Configure as output */
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    GPIO_InitStruct.Pin = map->pin;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;

    HAL_GPIO_Init(map->port, &GPIO_InitStruct);

    /* Ensure pin is HIGH */
    HAL_GPIO_WritePin(map->port, map->pin, GPIO_PIN_SET);

#if CONFIG_DRIVERS_DEBUG_ENABLED == 1
    sys_log_print_event_from_module(SYS_LOG_INFO, GPIO_MODULE_NAME, "MR pin initialized HIGH");
    sys_log_new_line();
#endif /* CONFIG_DRIVERS_DEBUG_ENABLED */

    return 0;
}
