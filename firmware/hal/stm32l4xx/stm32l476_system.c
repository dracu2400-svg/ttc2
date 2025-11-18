/**
 * \brief STM32L476RG System Configuration Implementation
 * \author TTC 2.0 Development Team
 * \version 2.0
 * \date 2025
 */

#include "stm32l476_system.h"
#include "stm32l4xx_hal.h"

/* Global variable for system clock */
uint32_t SystemCoreClock = SYSTEM_CLOCK_HZ;

/**
 * \brief System clock configuration
 */
int system_clock_config(void)
{
    RCC_OscInitTypeDef RCC_OscInitStruct = {0};
    RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

    /* Configure the main internal regulator output voltage */
    if (HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE1) != HAL_OK)
    {
        return -1;
    }

    /* Initialize HSE oscillator and configure PLL */
    RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE | RCC_OSCILLATORTYPE_LSE;
    RCC_OscInitStruct.HSEState = RCC_HSE_ON;
    RCC_OscInitStruct.LSEState = RCC_LSE_ON;
    RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
    RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
    RCC_OscInitStruct.PLL.PLLM = 1;                    /* VCO input = 8 MHz / 1 = 8 MHz */
    RCC_OscInitStruct.PLL.PLLN = 20;                   /* VCO output = 8 MHz * 20 = 160 MHz */
    RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV7;        /* PLLP = 160 MHz / 7 = 22.86 MHz (SAI) */
    RCC_OscInitStruct.PLL.PLLQ = RCC_PLLQ_DIV2;        /* PLLQ = 160 MHz / 2 = 80 MHz (USB, RNG) */
    RCC_OscInitStruct.PLL.PLLR = RCC_PLLR_DIV2;        /* PLLR = 160 MHz / 2 = 80 MHz (SYSCLK) */

    if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
    {
        return -1;
    }

    /* Initialize CPU, AHB and APB buses clocks */
    RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK |
                                  RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
    RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;  /* 80 MHz */
    RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;         /* HCLK = 80 MHz */
    RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;          /* PCLK1 = 80 MHz */
    RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;          /* PCLK2 = 80 MHz */

    /* Flash latency = 4 wait states for 80 MHz @ 3.3V (Range 1) */
    if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_4) != HAL_OK)
    {
        return -1;
    }

    /* Update SystemCoreClock variable */
    SystemCoreClockUpdate();

    return 0;
}

/**
 * \brief System initialization (called by startup code)
 */
void SystemInit(void)
{
    /* FPU settings - Enable CP10 and CP11 coprocessors */
#if (__FPU_PRESENT == 1) && (__FPU_USED == 1)
    SCB->CPACR |= ((3UL << 10*2)|(3UL << 11*2));  /* Enable FPU */
#endif

    /* Reset RCC clock configuration to default state */
    RCC->CR |= RCC_CR_MSION;                      /* Enable MSI */
    RCC->CFGR = 0x00000000U;                      /* Reset CFGR */
    RCC->CR &= ~(RCC_CR_HSEON | RCC_CR_CSSON | RCC_CR_PLLON | RCC_CR_PLLSAI1ON | RCC_CR_PLLSAI2ON);
    RCC->PLLCFGR = 0x00001000U;                   /* Reset PLLCFGR */
    RCC->CR &= ~RCC_CR_HSEBYP;                    /* Disable HSE bypass */
    RCC->CIER = 0x00000000U;                      /* Disable all interrupts */

    /* Configure flash prefetch, instruction cache, data cache */
#if (INSTRUCTION_CACHE_ENABLE != 0U)
    __HAL_FLASH_INSTRUCTION_CACHE_ENABLE();
#endif

#if (DATA_CACHE_ENABLE != 0U)
    __HAL_FLASH_DATA_CACHE_ENABLE();
#endif

#if (PREFETCH_ENABLE != 0U)
    __HAL_FLASH_PREFETCH_BUFFER_ENABLE();
#endif

    /* Set flash latency to 4 wait states for 80 MHz operation */
    __HAL_FLASH_SET_LATENCY(FLASH_LATENCY_4);
}

/**
 * \brief Update SystemCoreClock variable
 */
void SystemCoreClockUpdate(void)
{
    uint32_t tmp, msirange, pllvco, pllsource, pllm, pllr;

    /* Get SYSCLK source */
    tmp = RCC->CFGR & RCC_CFGR_SWS;

    switch (tmp)
    {
        case RCC_CFGR_SWS_MSI:  /* MSI used as system clock source */
            msirange = (RCC->CR & RCC_CR_MSIRANGE) >> 4U;
            SystemCoreClock = (32768U * (1U << (msirange + 1U)));
            break;

        case RCC_CFGR_SWS_HSI:  /* HSI used as system clock source */
            SystemCoreClock = HSI_VALUE;
            break;

        case RCC_CFGR_SWS_HSE:  /* HSE used as system clock source */
            SystemCoreClock = HSE_VALUE;
            break;

        case RCC_CFGR_SWS_PLL:  /* PLL used as system clock source */
            pllsource = (RCC->PLLCFGR & RCC_PLLCFGR_PLLSRC);
            pllm = ((RCC->PLLCFGR & RCC_PLLCFGR_PLLM) >> 4U) + 1U;

            if (pllsource == RCC_PLLSOURCE_HSE)
            {
                pllvco = (HSE_VALUE / pllm);
            }
            else if (pllsource == RCC_PLLSOURCE_HSI)
            {
                pllvco = (HSI_VALUE / pllm);
            }
            else /* MSI source */
            {
                msirange = (RCC->CR & RCC_CR_MSIRANGE) >> 4U;
                pllvco = ((32768U * (1U << (msirange + 1U))) / pllm);
            }

            pllvco = pllvco * ((RCC->PLLCFGR & RCC_PLLCFGR_PLLN) >> 8U);
            pllr = (((RCC->PLLCFGR & RCC_PLLCFGR_PLLR) >> 25U) + 1U) * 2U;
            SystemCoreClock = pllvco / pllr;
            break;

        default:
            SystemCoreClock = MSI_VALUE;
            break;
    }

    /* Compute HCLK clock frequency */
    tmp = (RCC->CFGR & RCC_CFGR_HPRE) >> 4U;
    if (tmp & 0x08U)
    {
        SystemCoreClock >>= ((tmp & 0x07U) + 1U);
    }
}

/**
 * \brief Get system clock frequency
 */
uint32_t system_get_sysclk(void)
{
    return HAL_RCC_GetSysClockFreq();
}

/**
 * \brief Get AHB clock frequency
 */
uint32_t system_get_hclk(void)
{
    return HAL_RCC_GetHCLKFreq();
}

/**
 * \brief Get APB1 clock frequency
 */
uint32_t system_get_pclk1(void)
{
    return HAL_RCC_GetPCLK1Freq();
}

/**
 * \brief Get APB2 clock frequency
 */
uint32_t system_get_pclk2(void)
{
    return HAL_RCC_GetPCLK2Freq();
}

/**
 * \brief Configure power for 80 MHz operation
 */
int system_power_config(void)
{
    /* Enable Power Control clock */
    __HAL_RCC_PWR_CLK_ENABLE();

    /* Set voltage scaling to Range 1 (1.2V) for 80 MHz operation */
    if (HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE1) != HAL_OK)
    {
        return -1;
    }

    return 0;
}

/**
 * \brief Enable CPU caches
 */
void system_enable_caches(void)
{
    __HAL_FLASH_INSTRUCTION_CACHE_ENABLE();
    __HAL_FLASH_DATA_CACHE_ENABLE();
    __HAL_FLASH_PREFETCH_BUFFER_ENABLE();
}

/**
 * \brief Configure flash latency
 */
void system_configure_flash(void)
{
    /* Set flash latency to 4 wait states for 80 MHz @ 3.3V */
    __HAL_FLASH_SET_LATENCY(FLASH_LATENCY_4);
}

/**
 * \brief Software system reset
 */
void system_reset(void)
{
    NVIC_SystemReset();
}

/**
 * \brief Get reset source
 */
uint32_t system_get_reset_source(void)
{
    return RCC->CSR;
}

/**
 * \brief Clear reset flags
 */
void system_clear_reset_flags(void)
{
    __HAL_RCC_CLEAR_RESET_FLAGS();
}
