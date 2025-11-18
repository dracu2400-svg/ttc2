/*
 * pwm.h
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
 * \brief PWM driver definition.
 *
 * \author Gabriel Mariano Marcelino <gabriel.mm8@gmail.com>
 *
 * \version 0.1.0
 *
 * \date 2025/11/18
 *
 * \defgroup pwm PWM
 * \ingroup drivers
 * \{
 */

#ifndef PWM_H_
#define PWM_H_

#include <stdint.h>
#include <stdbool.h>

#define PWM_MODULE_NAME         "PWM"

/**
 * \brief PWM channels (Timer_B compare registers).
 */
typedef enum
{
    PWM_CHANNEL_0=0,        /**< PWM channel 0 (Timer B0, CCR0). */
    PWM_CHANNEL_1,          /**< PWM channel 1 (Timer B0, CCR1). */
    PWM_CHANNEL_2,          /**< PWM channel 2 (Timer B0, CCR2). */
    PWM_CHANNEL_3,          /**< PWM channel 3 (Timer B0, CCR3). */
    PWM_CHANNEL_4,          /**< PWM channel 4 (Timer B0, CCR4). */
    PWM_CHANNEL_5,          /**< PWM channel 5 (Timer B0, CCR5). */
    PWM_CHANNEL_6           /**< PWM channel 6 (Timer B0, CCR6). */
} pwm_channel_t;

/**
 * \brief PWM configuration parameters.
 */
typedef struct
{
    uint32_t frequency_hz;  /**< PWM frequency in Hertz. */
    uint8_t duty_cycle;     /**< Initial duty cycle in percentage (0-100). */
} pwm_config_t;

/**
 * \brief PWM channel initialization.
 *
 * \param[in] channel is the PWM channel to initialize. It can be:
 * \parblock
 *      -\b PWM_CHANNEL_0
 *      -\b PWM_CHANNEL_1
 *      -\b PWM_CHANNEL_2
 *      -\b PWM_CHANNEL_3
 *      -\b PWM_CHANNEL_4
 *      -\b PWM_CHANNEL_5
 *      -\b PWM_CHANNEL_6
 *      .
 * \endparblock
 *
 * \param[in] config is the configuration of the PWM channel.
 *
 * \return The status/error code:
 *         - 0: Success
 *         - -1: Error (invalid channel or configuration)
 */
int pwm_init(pwm_channel_t channel, pwm_config_t config);

/**
 * \brief Sets the duty cycle of a PWM channel.
 *
 * \param[in] channel is the PWM channel. It can be:
 * \parblock
 *      -\b PWM_CHANNEL_0
 *      -\b PWM_CHANNEL_1
 *      -\b PWM_CHANNEL_2
 *      -\b PWM_CHANNEL_3
 *      -\b PWM_CHANNEL_4
 *      -\b PWM_CHANNEL_5
 *      -\b PWM_CHANNEL_6
 *      .
 * \endparblock
 *
 * \param[in] duty_cycle is the desired duty cycle in percentage (0-100).
 *
 * \return The status/error code:
 *         - 0: Success
 *         - -1: Error (invalid channel or duty cycle)
 */
int pwm_set_duty_cycle(pwm_channel_t channel, uint8_t duty_cycle);

/**
 * \brief Stops PWM output on a channel.
 *
 * \param[in] channel is the PWM channel to stop. It can be:
 * \parblock
 *      -\b PWM_CHANNEL_0
 *      -\b PWM_CHANNEL_1
 *      -\b PWM_CHANNEL_2
 *      -\b PWM_CHANNEL_3
 *      -\b PWM_CHANNEL_4
 *      -\b PWM_CHANNEL_5
 *      -\b PWM_CHANNEL_6
 *      .
 * \endparblock
 *
 * \return The status/error code:
 *         - 0: Success
 *         - -1: Error (invalid channel)
 */
int pwm_stop(pwm_channel_t channel);

/**
 * \brief Gets the current duty cycle of a PWM channel.
 *
 * \param[in] channel is the PWM channel. It can be:
 * \parblock
 *      -\b PWM_CHANNEL_0
 *      -\b PWM_CHANNEL_1
 *      -\b PWM_CHANNEL_2
 *      -\b PWM_CHANNEL_3
 *      -\b PWM_CHANNEL_4
 *      -\b PWM_CHANNEL_5
 *      -\b PWM_CHANNEL_6
 *      .
 * \endparblock
 *
 * \return The current duty cycle in percentage (0-100), or 0xFF on error.
 */
uint8_t pwm_get_duty_cycle(pwm_channel_t channel);

#endif /* PWM_H_ */

/** \} End of pwm group */
