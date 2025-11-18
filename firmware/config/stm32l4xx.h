/**
  ******************************************************************************
  * @file    stm32l4xx.h
  * @author  MCD Application Team
  * @brief   CMSIS STM32L4xx Device Peripheral Access Layer Header File.
  *
  *          The file is the unique include file that the application programmer
  *          is using in the C source code, usually in main.c. This file contains:
  *           - Configuration section that allows to select:
  *              - The STM32L4xx device used in the target application
  *              - To use or not the peripheral's drivers in application code(i.e.
  *                code will be based on direct access to peripheral's registers
  *                rather than drivers API).
  *              - To use or not the Header file of the HAL drivers
  *           - Data structures and the address mapping for all peripherals
  *           - Peripheral's registers declarations and bits definition
  *           - Macros to access peripheral's registers hardware
  *
  ******************************************************************************
  */

#ifndef __STM32L4xx_H
#define __STM32L4xx_H

#ifdef __cplusplus
 extern "C" {
#endif /* __cplusplus */

/** @addtogroup Library_configuration_section
  * @{
  */

/**
  * @brief STM32 Family
  */
#if !defined (STM32L4)
#define STM32L4
#endif /* STM32L4 */

/* Uncomment the line below according to the target STM32L4 device used in your
   application
  */

#if !defined (STM32L476xx)
  #define STM32L476xx   /*!< STM32L476RG Devices */
#endif

/*  Tip: To avoid modifying this file each time you need to switch between these
        devices, you can define the device in your toolchain compiler preprocessor.
  */

#if !defined  (USE_HAL_DRIVER)
/**
 * @brief Comment the line below if you will not use the peripherals drivers.
   In this case, these drivers will not be included and the application code will
   be based on direct access to peripherals registers
   */
  #define USE_HAL_DRIVER
#endif /* USE_HAL_DRIVER */

/**
  * @brief CMSIS Device version number
  */
#define __STM32L4_CMSIS_VERSION_MAIN   (0x01U) /*!< [31:24] main version */
#define __STM32L4_CMSIS_VERSION_SUB1   (0x07U) /*!< [23:16] sub1 version */
#define __STM32L4_CMSIS_VERSION_SUB2   (0x02U) /*!< [15:8]  sub2 version */
#define __STM32L4_CMSIS_VERSION_RC     (0x00U) /*!< [7:0]  release candidate */
#define __STM32L4_CMSIS_VERSION        ((__STM32L4_CMSIS_VERSION_MAIN << 24)\
                                       |(__STM32L4_CMSIS_VERSION_SUB1 << 16)\
                                       |(__STM32L4_CMSIS_VERSION_SUB2 << 8 )\
                                       |(__STM32L4_CMSIS_VERSION_RC))

/**
  * @}
  */

/** @addtogroup Device_Included
  * @{
  */

#if defined(STM32L476xx)
  /* Note: This is a placeholder. In a real implementation, you would include
     the actual CMSIS device header from STM32CubeL4 package */
  /* #include "stm32l476xx.h" */

  /* For this port, we're creating a minimal set of definitions */
  #include "core_cm4.h"
  #include <stdint.h>

  /* Peripheral memory map */
  #define FLASH_BASE            0x08000000UL /*!< FLASH base address */
  #define SRAM_BASE             0x20000000UL /*!< SRAM base address */
  #define PERIPH_BASE           0x40000000UL /*!< Peripheral base address */

  #define SRAM1_BASE            SRAM_BASE
  #define SRAM2_BASE            0x10000000UL

  /* RCC registers */
  #define RCC_BASE              (PERIPH_BASE + 0x00021000UL)

  typedef struct
  {
    volatile uint32_t CR;            /*!< RCC clock control register */
    volatile uint32_t ICSCR;         /*!< RCC internal clock sources calibration register */
    volatile uint32_t CFGR;          /*!< RCC clock configuration register */
    volatile uint32_t PLLCFGR;       /*!< RCC system PLL configuration register */
    volatile uint32_t PLLSAI1CFGR;   /*!< RCC PLL SAI1 configuration register */
    volatile uint32_t PLLSAI2CFGR;   /*!< RCC PLL SAI2 configuration register */
    volatile uint32_t CIER;          /*!< RCC clock interrupt enable register */
    volatile uint32_t CIFR;          /*!< RCC clock interrupt flag register */
    volatile uint32_t CICR;          /*!< RCC clock interrupt clear register */
         uint32_t RESERVED0;
    volatile uint32_t AHB1RSTR;      /*!< RCC AHB1 peripheral reset register */
    volatile uint32_t AHB2RSTR;      /*!< RCC AHB2 peripheral reset register */
    volatile uint32_t AHB3RSTR;      /*!< RCC AHB3 peripheral reset register */
         uint32_t RESERVED1;
    volatile uint32_t APB1RSTR1;     /*!< RCC APB1 peripheral reset register 1 */
    volatile uint32_t APB1RSTR2;     /*!< RCC APB1 peripheral reset register 2 */
    volatile uint32_t APB2RSTR;      /*!< RCC APB2 peripheral reset register */
         uint32_t RESERVED2;
    volatile uint32_t AHB1ENR;       /*!< RCC AHB1 peripheral clocks enable register */
    volatile uint32_t AHB2ENR;       /*!< RCC AHB2 peripheral clocks enable register */
    volatile uint32_t AHB3ENR;       /*!< RCC AHB3 peripheral clocks enable register */
         uint32_t RESERVED3;
    volatile uint32_t APB1ENR1;      /*!< RCC APB1 peripheral clocks enable register 1 */
    volatile uint32_t APB1ENR2;      /*!< RCC APB1 peripheral clocks enable register 2 */
    volatile uint32_t APB2ENR;       /*!< RCC APB2 peripheral clocks enable register */
         uint32_t RESERVED4;
    volatile uint32_t AHB1SMENR;     /*!< RCC AHB1 peripheral clocks enable in sleep and stop modes register */
    volatile uint32_t AHB2SMENR;     /*!< RCC AHB2 peripheral clocks enable in sleep and stop modes register */
    volatile uint32_t AHB3SMENR;     /*!< RCC AHB3 peripheral clocks enable in sleep and stop modes register */
         uint32_t RESERVED5;
    volatile uint32_t APB1SMENR1;    /*!< RCC APB1 peripheral clocks enable in sleep mode and stop modes register 1 */
    volatile uint32_t APB1SMENR2;    /*!< RCC APB1 peripheral clocks enable in sleep mode and stop modes register 2 */
    volatile uint32_t APB2SMENR;     /*!< RCC APB2 peripheral clocks enable in sleep mode and stop modes register */
         uint32_t RESERVED6;
    volatile uint32_t CCIPR;         /*!< RCC peripherals independent clock configuration register */
         uint32_t RESERVED7;
    volatile uint32_t BDCR;          /*!< RCC backup domain control register */
    volatile uint32_t CSR;           /*!< RCC clock control & status register */
  } RCC_TypeDef;

  #define RCC                   ((RCC_TypeDef *) RCC_BASE)

  /* RCC CR register bits */
  #define RCC_CR_MSION_Pos             (0U)
  #define RCC_CR_MSION                 (0x1UL << RCC_CR_MSION_Pos)
  #define RCC_CR_MSIRGSEL_Pos          (3U)
  #define RCC_CR_MSIRGSEL              (0x1UL << RCC_CR_MSIRGSEL_Pos)
  #define RCC_CR_MSIRANGE_Pos          (4U)
  #define RCC_CR_MSIRANGE              (0xFUL << RCC_CR_MSIRANGE_Pos)

  /* RCC CFGR register bits */
  #define RCC_CFGR_SWS_Pos             (2U)
  #define RCC_CFGR_SWS                 (0x3UL << RCC_CFGR_SWS_Pos)
  #define RCC_CFGR_HPRE_Pos            (4U)
  #define RCC_CFGR_HPRE                (0xFUL << RCC_CFGR_HPRE_Pos)

  /* RCC PLLCFGR register bits */
  #define RCC_PLLCFGR_PLLSRC_Pos       (0U)
  #define RCC_PLLCFGR_PLLSRC           (0x3UL << RCC_PLLCFGR_PLLSRC_Pos)
  #define RCC_PLLCFGR_PLLM_Pos         (4U)
  #define RCC_PLLCFGR_PLLM             (0x7UL << RCC_PLLCFGR_PLLM_Pos)
  #define RCC_PLLCFGR_PLLN_Pos         (8U)
  #define RCC_PLLCFGR_PLLN             (0x7FUL << RCC_PLLCFGR_PLLN_Pos)
  #define RCC_PLLCFGR_PLLR_Pos         (25U)
  #define RCC_PLLCFGR_PLLR             (0x3UL << RCC_PLLCFGR_PLLR_Pos)

  /* RCC CSR register bits */
  #define RCC_CSR_MSISRANGE_Pos        (8U)
  #define RCC_CSR_MSISRANGE            (0xFUL << RCC_CSR_MSISRANGE_Pos)

#else
 #error "Please select first the target STM32L4xx device used in your application"
#endif

/**
  * @}
  */

/**
  * @}
  */

/** @addtogroup Exported_macro
  * @{
  */

/**
  * @}
  */

#ifdef USE_HAL_DRIVER
 #include "stm32l4xx_hal_conf.h"
#endif /* USE_HAL_DRIVER */

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* __STM32L4xx_H */

/**
  * @}
  */

/**
  * @}
  */

/************************ (C) COPYRIGHT STMicroelectronics *****END OF FILE****/
