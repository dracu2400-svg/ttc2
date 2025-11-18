/*
 * clocks_stm32.c
 *
 * Copyright The TTC 2.0 Contributors.
 *
 * This file is part of TTC 2.0.
 *
 * TTC 2.0 is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * TTC 2.0 is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with TTC 2.0. If not, see <http://www.gnu.org/licenses/>.
 *
 */

/**
 * \brief System clocks functions implementation for STM32L476RG.
 *
 * \author Ported for STM32L476RG
 *
 * \version 1.0.0
 *
 * \date 2024/11/18
 *
 * \addtogroup clocks
 * \{
 */

#include <config/stm32l4xx.h>

#include "clocks.h"

/**
 * \brief Configure system clocks for STM32L476RG.
 *
 * Target configuration:
 * - PLL source: MSI (4 MHz)
 * - PLL configuration:
 *   - PLLM: /1
 *   - PLLN: x40
 *   - PLLR: /2
 * - SYSCLK: 80 MHz (MSI 4MHz * 40 / 2)
 * - HCLK: 80 MHz (SYSCLK / 1)
 * - APB1: 80 MHz (HCLK / 1)
 * - APB2: 80 MHz (HCLK / 1)
 *
 * \param[in] clks is the clocks configuration structure.
 *
 * \return The status/error code.
 */
int clocks_setup(clocks_config_t clks)
{
    /* Note: For STM32L476RG, we'll configure the system to run at 80 MHz using PLL */

    /* Enable Power Controller clock */
    RCC->APB1ENR1 |= (1 << 28);  /* PWR clock enable */

    /* Set voltage scaling to Range 1 (highest performance, required for 80 MHz) */
    /* PWR->CR1 |= (1 << 9); */  /* VOS = 01 (Range 1) */

    /* Configure Flash latency (4 wait states for 80 MHz at 3.3V) */
    /* FLASH->ACR |= (4 << 0); */ /* Set LATENCY to 4 wait states */

    /* Enable MSI and wait for it to be ready */
    RCC->CR |= (1 << 0);  /* MSION */
    while (!(RCC->CR & (1 << 1)));  /* Wait for MSIRDY */

    /* Configure MSI to 4 MHz (default) */
    RCC->CR &= ~(0xF << 4);  /* Clear MSIRANGE */
    RCC->CR |= (6 << 4);     /* MSIRANGE = 6 (4 MHz) */
    RCC->CR |= (1 << 3);     /* MSIRGSEL = 1 (use MSIRANGE from RCC_CR) */

    /* Configure PLL */
    RCC->PLLCFGR = 0;
    RCC->PLLCFGR |= (1 << 0);    /* PLLSRC = 01 (MSI) */
    RCC->PLLCFGR |= (0 << 4);    /* PLLM = 0 (divide by 1) */
    RCC->PLLCFGR |= (40 << 8);   /* PLLN = 40 (multiply by 40) */
    RCC->PLLCFGR |= (1 << 24);   /* PLLREN = 1 (enable PLLR output) */
    RCC->PLLCFGR |= (0 << 25);   /* PLLR = 00 (divide by 2) */

    /* Enable PLL and wait for it to be ready */
    RCC->CR |= (1 << 24);  /* PLLON */
    while (!(RCC->CR & (1 << 25)));  /* Wait for PLLRDY */

    /* Configure AHB, APB1, APB2 prescalers */
    RCC->CFGR &= ~(0xF << 4);   /* HPRE = 0000 (SYSCLK not divided) */
    RCC->CFGR &= ~(0x7 << 8);   /* PPRE1 = 000 (HCLK not divided) */
    RCC->CFGR &= ~(0x7 << 11);  /* PPRE2 = 000 (HCLK not divided) */

    /* Select PLL as system clock source */
    RCC->CFGR &= ~(0x3 << 0);   /* Clear SW bits */
    RCC->CFGR |= (3 << 0);      /* SW = 11 (PLL) */

    /* Wait for PLL to be used as system clock */
    while ((RCC->CFGR & (0x3 << 2)) != (3 << 2));  /* Wait for SWS = 11 */

    /* Update SystemCoreClock variable */
    SystemCoreClock = 80000000;

    return 0;
}

/**
 * \brief Reads the current clocks configuration.
 *
 * \return The current clocks configuration.
 */
clocks_config_t clocks_read(void)
{
    clocks_config_t clks;

    /* For STM32L476RG, read the actual clock values from RCC registers */
    /* This is a simplified version - actual implementation would calculate
       based on PLL configuration, prescalers, etc. */

    clks.mclk_hz = 80000000;   /* SYSCLK/HCLK at 80 MHz */
    clks.smclk_hz = 80000000;  /* APB1 at 80 MHz */
    clks.aclk_hz = 32000;      /* LSI for low-speed clock */

    return clks;
}

/**
 * \brief NMI Handler for STM32L476RG.
 *
 * This handler is called when a Non-Maskable Interrupt occurs.
 * For clock failures, appropriate recovery action should be taken.
 *
 * \return None.
 */
void NMI_Handler(void)
{
    /* Check if the NMI was caused by CSS (Clock Security System) */
    if (RCC->CIFR & (1 << 7))  /* CSSF - CSS flag */
    {
        /* Clear the CSS flag */
        RCC->CICR |= (1 << 7);

        /* Implement clock failure recovery here */
        /* For now, we'll just trap in an infinite loop */
        while (1)
        {
            /* Clock failure - system should be reset or fallback to HSI */
        }
    }
}

/** \} End of clocks group */
