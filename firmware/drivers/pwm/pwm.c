/*
 * pwm.c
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
 * \brief PWM driver implementation.
 *
 * \author Gabriel Mariano Marcelino <gabriel.mm8@gmail.com>
 *
 * \version 0.1.0
 *
 * \date 2025/11/18
 *
 * \addtogroup pwm
 * \{
 */

#include <hal/timer_b.h>
#include <hal/gpio.h>
#include <hal/ucs.h>

#include <config/config.h>
#include <system/sys_log/sys_log.h>

#include "pwm.h"

/* Timer B0 base address */
#define PWM_TIMER_BASE              TIMER_B0_BASE

/* PWM channel states */
static bool pwm_channel_0_active = false;
static bool pwm_channel_1_active = false;
static bool pwm_channel_2_active = false;
static bool pwm_channel_3_active = false;
static bool pwm_channel_4_active = false;
static bool pwm_channel_5_active = false;
static bool pwm_channel_6_active = false;

/* Store timer period and duty cycles for each channel */
static uint16_t pwm_timer_period = 0;
static uint8_t pwm_duty_cycle_ch0 = 0;
static uint8_t pwm_duty_cycle_ch1 = 0;
static uint8_t pwm_duty_cycle_ch2 = 0;
static uint8_t pwm_duty_cycle_ch3 = 0;
static uint8_t pwm_duty_cycle_ch4 = 0;
static uint8_t pwm_duty_cycle_ch5 = 0;
static uint8_t pwm_duty_cycle_ch6 = 0;

/**
 * \brief Gets the compare register for a channel.
 *
 * \param[in] channel is the PWM channel.
 *
 * \return The compare register offset.
 */
static uint16_t pwm_get_compare_register(pwm_channel_t channel)
{
    uint16_t reg = 0;

    switch(channel)
    {
        case PWM_CHANNEL_0:     reg = TIMER_B_CAPTURECOMPARE_REGISTER_0;      break;
        case PWM_CHANNEL_1:     reg = TIMER_B_CAPTURECOMPARE_REGISTER_1;      break;
        case PWM_CHANNEL_2:     reg = TIMER_B_CAPTURECOMPARE_REGISTER_2;      break;
        case PWM_CHANNEL_3:     reg = TIMER_B_CAPTURECOMPARE_REGISTER_3;      break;
        case PWM_CHANNEL_4:     reg = TIMER_B_CAPTURECOMPARE_REGISTER_4;      break;
        case PWM_CHANNEL_5:     reg = TIMER_B_CAPTURECOMPARE_REGISTER_5;      break;
        case PWM_CHANNEL_6:     reg = TIMER_B_CAPTURECOMPARE_REGISTER_6;      break;
        default:                                                              break;
    }

    return reg;
}

/**
 * \brief Checks if a PWM channel is already initialized.
 *
 * \param[in] channel is the PWM channel.
 *
 * \return TRUE/FALSE if the channel is initialized or not.
 */
static bool pwm_is_channel_active(pwm_channel_t channel)
{
    bool active = false;

    switch(channel)
    {
        case PWM_CHANNEL_0:     active = pwm_channel_0_active;     break;
        case PWM_CHANNEL_1:     active = pwm_channel_1_active;     break;
        case PWM_CHANNEL_2:     active = pwm_channel_2_active;     break;
        case PWM_CHANNEL_3:     active = pwm_channel_3_active;     break;
        case PWM_CHANNEL_4:     active = pwm_channel_4_active;     break;
        case PWM_CHANNEL_5:     active = pwm_channel_5_active;     break;
        case PWM_CHANNEL_6:     active = pwm_channel_6_active;     break;
        default:                                                   break;
    }

    return active;
}

/**
 * \brief Sets a PWM channel as active or inactive.
 *
 * \param[in] channel is the PWM channel.
 * \param[in] active is TRUE to mark as active, FALSE otherwise.
 *
 * \return None.
 */
static void pwm_set_channel_active(pwm_channel_t channel, bool active)
{
    switch(channel)
    {
        case PWM_CHANNEL_0:     pwm_channel_0_active = active;     break;
        case PWM_CHANNEL_1:     pwm_channel_1_active = active;     break;
        case PWM_CHANNEL_2:     pwm_channel_2_active = active;     break;
        case PWM_CHANNEL_3:     pwm_channel_3_active = active;     break;
        case PWM_CHANNEL_4:     pwm_channel_4_active = active;     break;
        case PWM_CHANNEL_5:     pwm_channel_5_active = active;     break;
        case PWM_CHANNEL_6:     pwm_channel_6_active = active;     break;
        default:                                                   break;
    }
}

/**
 * \brief Stores the duty cycle for a channel.
 *
 * \param[in] channel is the PWM channel.
 * \param[in] duty_cycle is the duty cycle percentage.
 *
 * \return None.
 */
static void pwm_store_duty_cycle(pwm_channel_t channel, uint8_t duty_cycle)
{
    switch(channel)
    {
        case PWM_CHANNEL_0:     pwm_duty_cycle_ch0 = duty_cycle;   break;
        case PWM_CHANNEL_1:     pwm_duty_cycle_ch1 = duty_cycle;   break;
        case PWM_CHANNEL_2:     pwm_duty_cycle_ch2 = duty_cycle;   break;
        case PWM_CHANNEL_3:     pwm_duty_cycle_ch3 = duty_cycle;   break;
        case PWM_CHANNEL_4:     pwm_duty_cycle_ch4 = duty_cycle;   break;
        case PWM_CHANNEL_5:     pwm_duty_cycle_ch5 = duty_cycle;   break;
        case PWM_CHANNEL_6:     pwm_duty_cycle_ch6 = duty_cycle;   break;
        default:                                                   break;
    }
}

int pwm_init(pwm_channel_t channel, pwm_config_t config)
{
    int err = 0;

    /* Validate inputs */
    if (channel > PWM_CHANNEL_6)
    {
    #if defined(CONFIG_DRIVERS_DEBUG_ENABLED) && (CONFIG_DRIVERS_DEBUG_ENABLED == 1)
        sys_log_print_event_from_module(SYS_LOG_ERROR, PWM_MODULE_NAME, "Error during initialization: Invalid channel!");
        sys_log_new_line();
    #endif /* CONFIG_DRIVERS_DEBUG_ENABLED */
        return -1;
    }

    if (config.duty_cycle > 100)
    {
    #if defined(CONFIG_DRIVERS_DEBUG_ENABLED) && (CONFIG_DRIVERS_DEBUG_ENABLED == 1)
        sys_log_print_event_from_module(SYS_LOG_ERROR, PWM_MODULE_NAME, "Error during initialization: Invalid duty cycle (must be 0-100)!");
        sys_log_new_line();
    #endif /* CONFIG_DRIVERS_DEBUG_ENABLED */
        return -1;
    }

    /* Calculate timer period based on desired frequency */
    /* Using SMCLK as clock source */
    uint32_t smclk_freq = UCS_getSMCLK();
    uint32_t timer_period = smclk_freq / config.frequency_hz;

    if (timer_period > 0xFFFF)
    {
        /* Period too large, need to use clock divider */
        /* Try divider of 8 */
        timer_period = smclk_freq / (config.frequency_hz * 8);

        if (timer_period > 0xFFFF)
        {
        #if defined(CONFIG_DRIVERS_DEBUG_ENABLED) && (CONFIG_DRIVERS_DEBUG_ENABLED == 1)
            sys_log_print_event_from_module(SYS_LOG_ERROR, PWM_MODULE_NAME, "Error: Frequency too low!");
            sys_log_new_line();
        #endif /* CONFIG_DRIVERS_DEBUG_ENABLED */
            return -1;
        }
    }

    pwm_timer_period = (uint16_t)timer_period;

    /* Calculate duty cycle value */
    uint16_t duty_value = (uint16_t)((timer_period * config.duty_cycle) / 100);

    /* Configure Timer_B for PWM output */
    Timer_B_outputPWMParam pwm_params = {0};

    pwm_params.clockSource = TIMER_B_CLOCKSOURCE_SMCLK;
    pwm_params.clockSourceDivider = TIMER_B_CLOCKSOURCE_DIVIDER_1;
    pwm_params.timerPeriod = (uint16_t)timer_period;
    pwm_params.compareRegister = pwm_get_compare_register(channel);
    pwm_params.compareOutputMode = TIMER_B_OUTPUTMODE_RESET_SET;
    pwm_params.dutyCycle = duty_value;

    /* Initialize PWM */
    Timer_B_outputPWM(PWM_TIMER_BASE, &pwm_params);

    /* Mark channel as active and store duty cycle */
    pwm_set_channel_active(channel, true);
    pwm_store_duty_cycle(channel, config.duty_cycle);

#if defined(CONFIG_DRIVERS_DEBUG_ENABLED) && (CONFIG_DRIVERS_DEBUG_ENABLED == 1)
    sys_log_print_event_from_module(SYS_LOG_INFO, PWM_MODULE_NAME, "Channel ");
    sys_log_print_uint(channel);
    sys_log_print_msg(" initialized with ");
    sys_log_print_uint(config.duty_cycle);
    sys_log_print_msg("% duty cycle at ");
    sys_log_print_uint(config.frequency_hz);
    sys_log_print_msg(" Hz");
    sys_log_new_line();
#endif /* CONFIG_DRIVERS_DEBUG_ENABLED */

    return err;
}

int pwm_set_duty_cycle(pwm_channel_t channel, uint8_t duty_cycle)
{
    int err = 0;

    /* Validate inputs */
    if (channel > PWM_CHANNEL_6)
    {
    #if defined(CONFIG_DRIVERS_DEBUG_ENABLED) && (CONFIG_DRIVERS_DEBUG_ENABLED == 1)
        sys_log_print_event_from_module(SYS_LOG_ERROR, PWM_MODULE_NAME, "Error setting duty cycle: Invalid channel!");
        sys_log_new_line();
    #endif /* CONFIG_DRIVERS_DEBUG_ENABLED */
        return -1;
    }

    if (duty_cycle > 100)
    {
    #if defined(CONFIG_DRIVERS_DEBUG_ENABLED) && (CONFIG_DRIVERS_DEBUG_ENABLED == 1)
        sys_log_print_event_from_module(SYS_LOG_ERROR, PWM_MODULE_NAME, "Error setting duty cycle: Invalid value (must be 0-100)!");
        sys_log_new_line();
    #endif /* CONFIG_DRIVERS_DEBUG_ENABLED */
        return -1;
    }

    if (!pwm_is_channel_active(channel))
    {
    #if defined(CONFIG_DRIVERS_DEBUG_ENABLED) && (CONFIG_DRIVERS_DEBUG_ENABLED == 1)
        sys_log_print_event_from_module(SYS_LOG_ERROR, PWM_MODULE_NAME, "Error: Channel ");
        sys_log_print_uint(channel);
        sys_log_print_msg(" not initialized!");
        sys_log_new_line();
    #endif /* CONFIG_DRIVERS_DEBUG_ENABLED */
        return -1;
    }

    /* Calculate new duty cycle value */
    uint16_t duty_value = (uint16_t)((pwm_timer_period * duty_cycle) / 100);

    /* Update compare value */
    Timer_B_setCompareValue(PWM_TIMER_BASE, pwm_get_compare_register(channel), duty_value);

    /* Store new duty cycle */
    pwm_store_duty_cycle(channel, duty_cycle);

    return err;
}

int pwm_stop(pwm_channel_t channel)
{
    int err = 0;

    /* Validate input */
    if (channel > PWM_CHANNEL_6)
    {
    #if defined(CONFIG_DRIVERS_DEBUG_ENABLED) && (CONFIG_DRIVERS_DEBUG_ENABLED == 1)
        sys_log_print_event_from_module(SYS_LOG_ERROR, PWM_MODULE_NAME, "Error stopping PWM: Invalid channel!");
        sys_log_new_line();
    #endif /* CONFIG_DRIVERS_DEBUG_ENABLED */
        return -1;
    }

    /* Set duty cycle to 0 */
    Timer_B_setCompareValue(PWM_TIMER_BASE, pwm_get_compare_register(channel), 0);

    /* Mark channel as inactive */
    pwm_set_channel_active(channel, false);
    pwm_store_duty_cycle(channel, 0);

#if defined(CONFIG_DRIVERS_DEBUG_ENABLED) && (CONFIG_DRIVERS_DEBUG_ENABLED == 1)
    sys_log_print_event_from_module(SYS_LOG_INFO, PWM_MODULE_NAME, "Channel ");
    sys_log_print_uint(channel);
    sys_log_print_msg(" stopped");
    sys_log_new_line();
#endif /* CONFIG_DRIVERS_DEBUG_ENABLED */

    return err;
}

uint8_t pwm_get_duty_cycle(pwm_channel_t channel)
{
    uint8_t duty = 0xFF;

    switch(channel)
    {
        case PWM_CHANNEL_0:     duty = pwm_duty_cycle_ch0;     break;
        case PWM_CHANNEL_1:     duty = pwm_duty_cycle_ch1;     break;
        case PWM_CHANNEL_2:     duty = pwm_duty_cycle_ch2;     break;
        case PWM_CHANNEL_3:     duty = pwm_duty_cycle_ch3;     break;
        case PWM_CHANNEL_4:     duty = pwm_duty_cycle_ch4;     break;
        case PWM_CHANNEL_5:     duty = pwm_duty_cycle_ch5;     break;
        case PWM_CHANNEL_6:     duty = pwm_duty_cycle_ch6;     break;
        default:                                               break;
    }

    return duty;
}

/** \} End of pwm group */
