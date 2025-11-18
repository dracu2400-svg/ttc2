/**
 * \brief STM32L476RG System Configuration and Initialization
 * \author TTC 2.0 Development Team
 * \version 2.0
 * \date 2025
 *
 * This file provides system-level configuration and initialization functions
 * for the STM32L476RG microcontroller used in TTC 2.0.
 *
 * Clock Configuration:
 * - System Clock (SYSCLK): 80 MHz from PLL
 * - AHB Clock (HCLK): 80 MHz
 * - APB1 Clock (PCLK1): 80 MHz
 * - APB2 Clock (PCLK2): 80 MHz
 * - PLL Source: HSE (8 MHz crystal)
 */

#ifndef __STM32L476_SYSTEM_H
#define __STM32L476_SYSTEM_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include "stm32l4xx.h"

/* ########################## System Clocks ############################# */
/**
 * \brief System clock frequencies (Hz)
 * These match the FreeRTOS requirements and radio timing
 */
#define SYSTEM_CLOCK_HZ         80000000U   /*!< 80 MHz system clock */
#define AHB_CLOCK_HZ            80000000U   /*!< 80 MHz AHB bus */
#define APB1_CLOCK_HZ           80000000U   /*!< 80 MHz APB1 bus */
#define APB2_CLOCK_HZ           80000000U   /*!< 80 MHz APB2 bus */

/**
 * \brief FreeRTOS tick rate
 * Must match FreeRTOSConfig.h configTICK_RATE_HZ
 */
#define RTOS_TICK_RATE_HZ       1000U       /*!< 1 ms tick period */

/* ########################## Power Configuration ######################## */
/**
 * \brief Voltage scaling range
 * Range 1: Up to 80 MHz operation (1.2V core)
 */
#define VOLTAGE_SCALE_RANGE     PWR_REGULATOR_VOLTAGE_SCALE1

/* ########################## Function Prototypes ######################## */

/**
 * \brief Initialize system clocks
 *
 * Configures the STM32L476RG clock tree:
 * - HSE: 8 MHz external crystal
 * - PLL: HSE -> 80 MHz (M=1, N=20, R=2)
 * - SYSCLK: 80 MHz from PLL
 * - AHB: 80 MHz (HCLK)
 * - APB1: 80 MHz (PCLK1)
 * - APB2: 80 MHz (PCLK2)
 *
 * \return 0 on success, -1 on failure
 */
int system_clock_config(void);

/**
 * \brief Initialize system before main()
 *
 * Called by startup code before main(). Performs minimal initialization:
 * - FPU configuration
 * - Flash latency
 * - Vector table relocation (if needed)
 * - Data/Instruction cache
 *
 * Do NOT call this directly - it's called automatically by startup code.
 */
void SystemInit(void);

/**
 * \brief Update SystemCoreClock variable
 *
 * Updates the SystemCoreClock variable based on current clock configuration.
 * Call after any clock reconfiguration.
 */
void SystemCoreClockUpdate(void);

/**
 * \brief Get current system clock frequency
 *
 * \return System clock frequency in Hz
 */
uint32_t system_get_sysclk(void);

/**
 * \brief Get current AHB clock frequency
 *
 * \return AHB clock frequency in Hz
 */
uint32_t system_get_hclk(void);

/**
 * \brief Get current APB1 clock frequency
 *
 * \return APB1 clock frequency in Hz
 */
uint32_t system_get_pclk1(void);

/**
 * \brief Get current APB2 clock frequency
 *
 * \return APB2 clock frequency in Hz
 */
uint32_t system_get_pclk2(void);

/**
 * \brief Configure power for 80 MHz operation
 *
 * Sets voltage scaling to Range 1 for maximum performance.
 *
 * \return 0 on success, -1 on failure
 */
int system_power_config(void);

/**
 * \brief Enable CPU caches
 *
 * Enables instruction and data caches for improved performance.
 */
void system_enable_caches(void);

/**
 * \brief Configure flash latency
 *
 * Sets flash wait states appropriate for 80 MHz @ 3.3V.
 * Required: 4 wait states
 */
void system_configure_flash(void);

/**
 * \brief Software reset
 *
 * Performs a software reset of the entire system.
 */
void system_reset(void);

/**
 * \brief Get reset source
 *
 * \return Reset cause flags (RCC_CSR register)
 */
uint32_t system_get_reset_source(void);

/**
 * \brief Clear reset flags
 *
 * Clears the reset cause flags in RCC_CSR.
 */
void system_clear_reset_flags(void);

/* ########################## Clock Tree Diagram ######################### */
/**
 * STM32L476RG Clock Configuration for TTC 2.0:
 *
 *                    ┌─────────┐
 *         HSE 8MHz ──┤   PLL   │── 80 MHz (VCO = 160 MHz)
 *                    │  M=1    │
 *                    │  N=20   │
 *                    │  R=2    │
 *                    └────┬────┘
 *                         │
 *                    SYSCLK 80 MHz
 *                         │
 *                    ┌────┴────┐
 *                    │  AHB    │ (/1)
 *                    │ Prescaler│
 *                    └────┬────┘
 *                         │
 *                    HCLK 80 MHz
 *              ┌──────────┼──────────┐
 *              │          │          │
 *         ┌────┴───┐ ┌────┴───┐ ┌───┴────┐
 *         │ APB1   │ │ APB2   │ │  AHB   │
 *         │ (/1)   │ │ (/1)   │ │Peripherals│
 *         └────┬───┘ └────┬───┘ └────────┘
 *              │          │
 *        PCLK1 80MHz  PCLK2 80MHz
 *              │          │
 *     ┌────────┴────┐     └──────────┐
 *     │             │                 │
 *  UART1-3      I2C1-3             SPI1-3
 *  TIM2-7       ADC1-3             USART1
 *  IWDG         RTC                GPIO
 */

#ifdef __cplusplus
}
#endif

#endif /* __STM32L476_SYSTEM_H */
