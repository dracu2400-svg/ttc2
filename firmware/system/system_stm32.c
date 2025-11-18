/*
 * system_stm32.c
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
 * \brief System management routines implementation for STM32L476RG.
 *
 * \author Gabriel Mariano Marcelino <gabriel.mm8@gmail.com>
 * \author Miguel Boing <miguelboing13@gmail.com>
 * \author Ported for STM32L476RG
 *
 * \version 1.0.0
 *
 * \date 2024/11/18
 *
 * \addtogroup system
 * \{
 */

#include <config/stm32l4xx.h>
#include <drivers/gpio/gpio.h>
#include <devices/media/media.h>
#include <app/structs/ttc_data.h>

#include "system.h"

static sys_time_t sys_time = 0;

#define SYSTEM_CRC8_INITIAL_VAL   0x00U       /* CRC8-CCITT initial value. */
#define SYSTEM_CRC8_POLYNOMIAL    0x07U       /* CRC8-CCITT polynomial. */

/* STM32 Flash Information Block address (using end of flash for persistence) */
#define STM32_FLASH_INFO_ADDR     0x080FF000UL  /* Last 4KB of flash */

static uint8_t system_crc8(uint8_t *data, uint8_t len);

int system_reset_count(void)
{
    int err = -1;

    uint8_t buf[3] = {0};

    /* Getting the previous reset count parameter */
    if (media_read(MEDIA_INT_FLASH, 0U, STM32_FLASH_INFO_ADDR, buf, 3U) == 0)
    {
        if (buf[2] == system_crc8(buf, 2U))
        {
            ttc_data_buf.reset_counter = (uint16_t)(buf[0]) | ((uint16_t)(buf[1]) << 8U);

            err = 0;

            if (ttc_data_buf.reset_counter == UINT16_MAX)
            {
                ttc_data_buf.reset_counter = 0U;
            }
        }
    }

    if (err != 0)
    {
        /* Failed to get last reset counter, reseting the parameter... */
        ttc_data_buf.reset_counter = 0U;
    }

    ttc_data_buf.reset_counter++;

    if (media_erase(MEDIA_INT_FLASH, STM32_FLASH_INFO_ADDR) == 0)
    {
        buf[0] = (uint8_t)(ttc_data_buf.reset_counter & 0xFF);
        buf[1] = (uint8_t)(ttc_data_buf.reset_counter >> 8U);
        buf[2] = system_crc8(buf, 2U);

        err = media_write(MEDIA_INT_FLASH, 0U, STM32_FLASH_INFO_ADDR, buf, 3U);
    }

    return err;
}

/**
 * \brief Triggers a system reset for STM32.
 *
 * Uses NVIC System Reset Request to perform a soft reset of the system.
 *
 * \return None (function does not return).
 */
void system_reset(void)
{
    /* Ensure all outstanding memory accesses included buffered writes are completed before reset */
    __DSB();

    /* Request system reset via NVIC */
    SCB->AIRCR = ((0x5FA << SCB_AIRCR_VECTKEY_Pos) |  /* VECTKEY = 0x5FA (required) */
                  (SCB->AIRCR & SCB_AIRCR_PRIGROUP_Msk) |  /* Keep priority group */
                  SCB_AIRCR_SYSRESETREQ_Msk);  /* System Reset Request */

    /* Ensure completion of memory access */
    __DSB();

    /* Wait for reset */
    while (1)
    {
        __NOP();
    }
}

/**
 * \brief Gets the reset cause from STM32 RCC CSR register.
 *
 * STM32L4 Reset Flags (RCC->CSR):
 * - Bit 31: LPWRRSTF (Low-power reset flag)
 * - Bit 30: WWDGRSTF (Window watchdog reset flag)
 * - Bit 29: IWDGRSTF (Independent watchdog reset flag)
 * - Bit 28: SFTRSTF (Software reset flag)
 * - Bit 27: BORRSTF (BOR reset flag)
 * - Bit 26: PINRSTF (Pin reset flag)
 * - Bit 25: OBLRSTF (Option byte loader reset flag)
 * - Bit 24: FWRSTF (Firewall reset flag)
 *
 * \return The reset cause code.
 */
uint8_t system_get_reset_cause(void)
{
    uint8_t reset_cause = 0;

    /* Read the reset flags from RCC CSR register */
    uint32_t csr = RCC->CSR;

    /* Extract reset cause bits (bits 31:24) */
    reset_cause = (uint8_t)((csr >> 24) & 0xFF);

    /* Clear reset flags by setting RMVF bit */
    RCC->CSR |= (1 << 23);  /* RMVF bit */

    return reset_cause;
}

void system_set_time(sys_time_t tm)
{
    sys_time = tm;
}

void system_increment_time(void)
{
    sys_time++;
}

sys_time_t system_get_time(void)
{
    return sys_time;
}

sys_hw_version_t system_get_hw_version(void)
{
    gpio_pin_t bit_0_pin = GPIO_PIN_34;
    gpio_pin_t bit_1_pin = GPIO_PIN_35;

    sys_hw_version_t res = HW_VERSION_UNKNOWN;

    gpio_config_t pin_conf = {0};

    pin_conf.mode = GPIO_MODE_INPUT;

    /* Initializing bit 0 GPIO pin */
    if (gpio_init(bit_0_pin, pin_conf) == 0)
    {
        /* Initializing bit 1 GPIO pin */
        if (gpio_init(bit_1_pin, pin_conf) == 0)
        {
            int bit_0_state = gpio_get_state(bit_0_pin);
            int bit_1_state = gpio_get_state(bit_1_pin);

            if ((bit_0_state != -1) && (bit_1_state != -1))
            {
                res = ((uint8_t)bit_1_state << 1) | (uint8_t)bit_0_state;
            }
        }
    }

    return res;
}

static uint8_t system_crc8(uint8_t *data, uint8_t len)
{
    uint8_t crc = SYSTEM_CRC8_INITIAL_VAL;

    uint8_t i = 0U;
    for(i = 0; i < len; i++)
    {
        crc ^= data[i];

        uint8_t j = 0U;
        for (j = 0U; j < 8U; j++)
        {
            crc = (crc << 1) ^ ((crc & 0x80U) ? SYSTEM_CRC8_POLYNOMIAL : 0U);
        }

        crc &= 0xFFU;
    }

    return crc;
}

/** \} End of system group */
