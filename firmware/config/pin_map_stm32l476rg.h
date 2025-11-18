/**
 * \brief STM32L476RG Pin Mapping Header
 *
 * \author TTC 2.0 Port Team
 *
 * \version 1.0.0
 *
 * \date 2024/11/18
 *
 * This file defines the mapping between abstract GPIO pin numbers
 * (GPIO_PIN_0 to GPIO_PIN_69) and physical STM32L476RG GPIO pins.
 */

#ifndef PIN_MAP_STM32L476RG_H_
#define PIN_MAP_STM32L476RG_H_

#include <stdint.h>

/**
 * \brief STM32 GPIO Port definitions
 */
typedef enum {
    STM32_GPIO_PORT_A = 0,
    STM32_GPIO_PORT_B,
    STM32_GPIO_PORT_C,
    STM32_GPIO_PORT_D,
    STM32_GPIO_PORT_E,
    STM32_GPIO_PORT_F,
    STM32_GPIO_PORT_G,
    STM32_GPIO_PORT_H
} stm32_gpio_port_t;

/**
 * \brief STM32 GPIO Pin mapping structure
 */
typedef struct {
    stm32_gpio_port_t port;
    uint8_t pin;
} stm32_gpio_map_t;

/**
 * \brief Pin mapping table from abstract GPIO_PIN_x to STM32 GPIO
 *
 * Index into this array using the abstract GPIO pin number (0-69)
 * to get the corresponding STM32 port and pin.
 *
 * Example:
 *   stm32_gpio_map_t mapping = stm32_pin_map[GPIO_PIN_0];
 *   // mapping.port = STM32_GPIO_PORT_A
 *   // mapping.pin = 0
 */
static const stm32_gpio_map_t stm32_pin_map[70] = {
    /* GPIO_PIN_0  - GPIO_PIN_15: Port A */
    {STM32_GPIO_PORT_A, 0},   /* GPIO_PIN_0  -> PA0  */
    {STM32_GPIO_PORT_A, 1},   /* GPIO_PIN_1  -> PA1  */
    {STM32_GPIO_PORT_A, 2},   /* GPIO_PIN_2  -> PA2  (USART2_TX) */
    {STM32_GPIO_PORT_A, 3},   /* GPIO_PIN_3  -> PA3  (USART2_RX) */
    {STM32_GPIO_PORT_A, 4},   /* GPIO_PIN_4  -> PA4  (SPI1_NSS) */
    {STM32_GPIO_PORT_A, 5},   /* GPIO_PIN_5  -> PA5  (SPI1_SCK) */
    {STM32_GPIO_PORT_A, 6},   /* GPIO_PIN_6  -> PA6  (SPI1_MISO) */
    {STM32_GPIO_PORT_A, 7},   /* GPIO_PIN_7  -> PA7  (SPI1_MOSI) */
    {STM32_GPIO_PORT_A, 8},   /* GPIO_PIN_8  -> PA8  */
    {STM32_GPIO_PORT_A, 9},   /* GPIO_PIN_9  -> PA9  (USART1_TX) */
    {STM32_GPIO_PORT_A, 10},  /* GPIO_PIN_10 -> PA10 (USART1_RX) */
    {STM32_GPIO_PORT_A, 11},  /* GPIO_PIN_11 -> PA11 (USB_DM) */
    {STM32_GPIO_PORT_A, 12},  /* GPIO_PIN_12 -> PA12 (USB_DP) */
    {STM32_GPIO_PORT_A, 13},  /* GPIO_PIN_13 -> PA13 (SWDIO) */
    {STM32_GPIO_PORT_A, 14},  /* GPIO_PIN_14 -> PA14 (SWCLK) */
    {STM32_GPIO_PORT_A, 15},  /* GPIO_PIN_15 -> PA15 */

    /* GPIO_PIN_16 - GPIO_PIN_31: Port B */
    {STM32_GPIO_PORT_B, 0},   /* GPIO_PIN_16 -> PB0  */
    {STM32_GPIO_PORT_B, 1},   /* GPIO_PIN_17 -> PB1  */
    {STM32_GPIO_PORT_B, 2},   /* GPIO_PIN_18 -> PB2  */
    {STM32_GPIO_PORT_B, 3},   /* GPIO_PIN_19 -> PB3  (SWO) */
    {STM32_GPIO_PORT_B, 4},   /* GPIO_PIN_20 -> PB4  */
    {STM32_GPIO_PORT_B, 5},   /* GPIO_PIN_21 -> PB5  */
    {STM32_GPIO_PORT_B, 6},   /* GPIO_PIN_22 -> PB6  (I2C1_SCL) */
    {STM32_GPIO_PORT_B, 7},   /* GPIO_PIN_23 -> PB7  (I2C1_SDA) */
    {STM32_GPIO_PORT_B, 8},   /* GPIO_PIN_24 -> PB8  */
    {STM32_GPIO_PORT_B, 9},   /* GPIO_PIN_25 -> PB9  */
    {STM32_GPIO_PORT_B, 10},  /* GPIO_PIN_26 -> PB10 (I2C2_SCL) */
    {STM32_GPIO_PORT_B, 11},  /* GPIO_PIN_27 -> PB11 (I2C2_SDA) */
    {STM32_GPIO_PORT_B, 12},  /* GPIO_PIN_28 -> PB12 (SPI2_NSS) */
    {STM32_GPIO_PORT_B, 13},  /* GPIO_PIN_29 -> PB13 (SPI2_SCK) */
    {STM32_GPIO_PORT_B, 14},  /* GPIO_PIN_30 -> PB14 (SPI2_MISO) */
    {STM32_GPIO_PORT_B, 15},  /* GPIO_PIN_31 -> PB15 (SPI2_MOSI) */

    /* GPIO_PIN_32 - GPIO_PIN_47: Port C */
    {STM32_GPIO_PORT_C, 0},   /* GPIO_PIN_32 -> PC0  (ADC1_IN1) */
    {STM32_GPIO_PORT_C, 1},   /* GPIO_PIN_33 -> PC1  (ADC1_IN2) */
    {STM32_GPIO_PORT_C, 2},   /* GPIO_PIN_34 -> PC2  (HW Version Bit 0) */
    {STM32_GPIO_PORT_C, 3},   /* GPIO_PIN_35 -> PC3  (HW Version Bit 1) */
    {STM32_GPIO_PORT_C, 4},   /* GPIO_PIN_36 -> PC4  (ADC1_IN13) */
    {STM32_GPIO_PORT_C, 5},   /* GPIO_PIN_37 -> PC5  (ADC1_IN14) */
    {STM32_GPIO_PORT_C, 6},   /* GPIO_PIN_38 -> PC6  */
    {STM32_GPIO_PORT_C, 7},   /* GPIO_PIN_39 -> PC7  */
    {STM32_GPIO_PORT_C, 8},   /* GPIO_PIN_40 -> PC8  */
    {STM32_GPIO_PORT_C, 9},   /* GPIO_PIN_41 -> PC9  */
    {STM32_GPIO_PORT_C, 10},  /* GPIO_PIN_42 -> PC10 (SPI3_SCK) */
    {STM32_GPIO_PORT_C, 11},  /* GPIO_PIN_43 -> PC11 (SPI3_MISO) */
    {STM32_GPIO_PORT_C, 12},  /* GPIO_PIN_44 -> PC12 (SPI3_MOSI) */
    {STM32_GPIO_PORT_C, 13},  /* GPIO_PIN_45 -> PC13 (User Button) */
    {STM32_GPIO_PORT_C, 14},  /* GPIO_PIN_46 -> PC14 (OSC32_IN) */
    {STM32_GPIO_PORT_C, 15},  /* GPIO_PIN_47 -> PC15 (OSC32_OUT) */

    /* GPIO_PIN_48 - GPIO_PIN_63: Port D */
    {STM32_GPIO_PORT_D, 0},   /* GPIO_PIN_48 -> PD0  */
    {STM32_GPIO_PORT_D, 1},   /* GPIO_PIN_49 -> PD1  */
    {STM32_GPIO_PORT_D, 2},   /* GPIO_PIN_50 -> PD2  */
    {STM32_GPIO_PORT_D, 3},   /* GPIO_PIN_51 -> PD3  */
    {STM32_GPIO_PORT_D, 4},   /* GPIO_PIN_52 -> PD4  */
    {STM32_GPIO_PORT_D, 5},   /* GPIO_PIN_53 -> PD5  */
    {STM32_GPIO_PORT_D, 6},   /* GPIO_PIN_54 -> PD6  */
    {STM32_GPIO_PORT_D, 7},   /* GPIO_PIN_55 -> PD7  */
    {STM32_GPIO_PORT_D, 8},   /* GPIO_PIN_56 -> PD8  */
    {STM32_GPIO_PORT_D, 9},   /* GPIO_PIN_57 -> PD9  */
    {STM32_GPIO_PORT_D, 10},  /* GPIO_PIN_58 -> PD10 */
    {STM32_GPIO_PORT_D, 11},  /* GPIO_PIN_59 -> PD11 */
    {STM32_GPIO_PORT_D, 12},  /* GPIO_PIN_60 -> PD12 */
    {STM32_GPIO_PORT_D, 13},  /* GPIO_PIN_61 -> PD13 */
    {STM32_GPIO_PORT_D, 14},  /* GPIO_PIN_62 -> PD14 */
    {STM32_GPIO_PORT_D, 15},  /* GPIO_PIN_63 -> PD15 */

    /* GPIO_PIN_64 - GPIO_PIN_69: Port E */
    {STM32_GPIO_PORT_E, 0},   /* GPIO_PIN_64 -> PE0  */
    {STM32_GPIO_PORT_E, 1},   /* GPIO_PIN_65 -> PE1  */
    {STM32_GPIO_PORT_E, 2},   /* GPIO_PIN_66 -> PE2  */
    {STM32_GPIO_PORT_E, 3},   /* GPIO_PIN_67 -> PE3  */
    {STM32_GPIO_PORT_E, 4},   /* GPIO_PIN_68 -> PE4  */
    {STM32_GPIO_PORT_E, 5}    /* GPIO_PIN_69 -> PE5  */
};

/**
 * \brief Get STM32 GPIO port base address
 *
 * \param[in] port STM32 GPIO port identifier
 *
 * \return Base address of the GPIO port peripheral
 */
static inline uint32_t stm32_gpio_get_port_base(stm32_gpio_port_t port)
{
    const uint32_t gpio_base_addresses[] = {
        0x48000000,  /* GPIOA */
        0x48000400,  /* GPIOB */
        0x48000800,  /* GPIOC */
        0x48000C00,  /* GPIOD */
        0x48001000,  /* GPIOE */
        0x48001400,  /* GPIOF */
        0x48001800,  /* GPIOG */
        0x48001C00   /* GPIOH */
    };

    return gpio_base_addresses[port];
}

/**
 * \brief Get STM32 GPIO port name as string
 *
 * \param[in] port STM32 GPIO port identifier
 *
 * \return Port name string (e.g., "GPIOA")
 */
static inline const char* stm32_gpio_get_port_name(stm32_gpio_port_t port)
{
    const char* port_names[] = {
        "GPIOA", "GPIOB", "GPIOC", "GPIOD",
        "GPIOE", "GPIOF", "GPIOG", "GPIOH"
    };

    return port_names[port];
}

#endif /* PIN_MAP_STM32L476RG_H_ */
