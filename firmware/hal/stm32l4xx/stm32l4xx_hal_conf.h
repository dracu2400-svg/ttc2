/**
 * \brief STM32L4xx HAL Configuration File for TTC 2.0
 * \author TTC 2.0 Development Team
 * \version 2.0
 * \date 2025
 *
 * This file configures the STM32L4 HAL drivers for the TTC 2.0 satellite
 * communication subsystem running on STM32L476RG.
 *
 * Target MCU: STM32L476RG
 * - ARM Cortex-M4 @ 80 MHz
 * - 128 KB SRAM
 * - 1 MB Flash
 */

#ifndef __STM32L4xx_HAL_CONF_H
#define __STM32L4xx_HAL_CONF_H

#ifdef __cplusplus
extern "C" {
#endif

/* ########################## Module Selection ############################ */
/**
 * \brief Enabled HAL modules for TTC 2.0
 * Comment out unused modules to reduce code size
 */
#define HAL_MODULE_ENABLED
#define HAL_ADC_MODULE_ENABLED
#define HAL_CRC_MODULE_ENABLED
#define HAL_CORTEX_MODULE_ENABLED
#define HAL_DMA_MODULE_ENABLED
#define HAL_FLASH_MODULE_ENABLED
#define HAL_GPIO_MODULE_ENABLED
#define HAL_I2C_MODULE_ENABLED
#define HAL_IWDG_MODULE_ENABLED
#define HAL_PWR_MODULE_ENABLED
#define HAL_RCC_MODULE_ENABLED
#define HAL_RTC_MODULE_ENABLED
#define HAL_SPI_MODULE_ENABLED
#define HAL_TIM_MODULE_ENABLED
#define HAL_UART_MODULE_ENABLED
#define HAL_USART_MODULE_ENABLED
#define HAL_WWDG_MODULE_ENABLED

/* ########################## Oscillator Values ########################### */
/**
 * \brief External High Speed Oscillator (HSE)
 * TTC 2.0 uses 8 MHz external crystal
 */
#if !defined(HSE_VALUE)
#define HSE_VALUE            8000000U  /*!< 8 MHz crystal */
#endif

#if !defined(HSE_STARTUP_TIMEOUT)
#define HSE_STARTUP_TIMEOUT  100U      /*!< Time out for HSE start up, in ms */
#endif

/**
 * \brief Internal High Speed Oscillator (HSI)
 * STM32L476RG internal RC oscillator
 */
#if !defined(HSI_VALUE)
#define HSI_VALUE            16000000U /*!< 16 MHz RC oscillator */
#endif

/**
 * \brief Low Speed External Oscillator (LSE)
 * Used for RTC - 32.768 kHz crystal
 */
#if !defined(LSE_VALUE)
#define LSE_VALUE            32768U    /*!< 32.768 kHz crystal */
#endif

#if !defined(LSE_STARTUP_TIMEOUT)
#define LSE_STARTUP_TIMEOUT  5000U     /*!< Time out for LSE start up, in ms */
#endif

/**
 * \brief Low Speed Internal Oscillator (LSI)
 * Used as backup for RTC if LSE fails
 */
#if !defined(LSI_VALUE)
#define LSI_VALUE            32000U    /*!< ~32 kHz RC oscillator */
#endif

/**
 * \brief Multi-Speed Internal Oscillator (MSI)
 * STM32L4 default clock source
 */
#if !defined(MSI_VALUE)
#define MSI_VALUE            4000000U  /*!< 4 MHz default MSI */
#endif

/* ########################## System Configuration ######################## */
/**
 * \brief External SRAM (not used on TTC 2.0)
 */
#if !defined(DATA_CACHE_ENABLE)
#define DATA_CACHE_ENABLE    1U
#endif

#if !defined(INSTRUCTION_CACHE_ENABLE)
#define INSTRUCTION_CACHE_ENABLE 1U
#endif

#if !defined(PREFETCH_ENABLE)
#define PREFETCH_ENABLE      1U
#endif

/**
 * \brief VDD value
 * Used for peripheral voltage configuration
 */
#if !defined(VDD_VALUE)
#define VDD_VALUE            3300U     /*!< 3.3V power supply */
#endif

/**
 * \brief Tick interrupt priority
 * Must be higher than FreeRTOS configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY
 */
#if !defined(TICK_INT_PRIORITY)
#define TICK_INT_PRIORITY    15U       /*!< Lowest priority */
#endif

/**
 * \brief Use FreeRTOS tick
 * Set to 1 when using FreeRTOS
 */
#define USE_RTOS             1U
#define USE_HAL_TIM_REGISTER_CALLBACKS 0U

/* ########################## Assert Selection ############################ */
/**
 * \brief HAL assert macro for parameter checking
 * Enable in debug builds, disable in release
 */
#ifdef DEBUG
  #define USE_FULL_ASSERT    1U
  #define assert_param(expr) ((expr) ? (void)0U : assert_failed((uint8_t *)__FILE__, __LINE__))
  void assert_failed(uint8_t *file, uint32_t line);
#else
  #define USE_FULL_ASSERT    0U
  #define assert_param(expr) ((void)0U)
#endif

/* ########################## SPI Configuration ########################### */
/**
 * \brief SPI CRC calculation
 * Disable for faster operation if not needed
 */
#define USE_SPI_CRC          0U

/* ########################## HAL includes ################################ */
#ifdef HAL_RCC_MODULE_ENABLED
  #include "stm32l4xx_hal_rcc.h"
#endif

#ifdef HAL_GPIO_MODULE_ENABLED
  #include "stm32l4xx_hal_gpio.h"
#endif

#ifdef HAL_DMA_MODULE_ENABLED
  #include "stm32l4xx_hal_dma.h"
#endif

#ifdef HAL_CORTEX_MODULE_ENABLED
  #include "stm32l4xx_hal_cortex.h"
#endif

#ifdef HAL_ADC_MODULE_ENABLED
  #include "stm32l4xx_hal_adc.h"
#endif

#ifdef HAL_CRC_MODULE_ENABLED
  #include "stm32l4xx_hal_crc.h"
#endif

#ifdef HAL_FLASH_MODULE_ENABLED
  #include "stm32l4xx_hal_flash.h"
#endif

#ifdef HAL_I2C_MODULE_ENABLED
  #include "stm32l4xx_hal_i2c.h"
#endif

#ifdef HAL_IWDG_MODULE_ENABLED
  #include "stm32l4xx_hal_iwdg.h"
#endif

#ifdef HAL_PWR_MODULE_ENABLED
  #include "stm32l4xx_hal_pwr.h"
#endif

#ifdef HAL_RTC_MODULE_ENABLED
  #include "stm32l4xx_hal_rtc.h"
#endif

#ifdef HAL_SPI_MODULE_ENABLED
  #include "stm32l4xx_hal_spi.h"
#endif

#ifdef HAL_TIM_MODULE_ENABLED
  #include "stm32l4xx_hal_tim.h"
#endif

#ifdef HAL_UART_MODULE_ENABLED
  #include "stm32l4xx_hal_uart.h"
#endif

#ifdef HAL_USART_MODULE_ENABLED
  #include "stm32l4xx_hal_usart.h"
#endif

#ifdef HAL_WWDG_MODULE_ENABLED
  #include "stm32l4xx_hal_wwdg.h"
#endif

#ifdef __cplusplus
}
#endif

#endif /* __STM32L4xx_HAL_CONF_H */
