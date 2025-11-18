/*
 * mppt.h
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
 * \brief MPPT (Maximum Power Point Tracking) device definition.
 *
 * \author Gabriel Mariano Marcelino <gabriel.mm8@gmail.com>
 *
 * \version 0.1.0
 *
 * \date 2025/11/18
 *
 * \defgroup mppt MPPT
 * \ingroup devices
 * \{
 */

#ifndef MPPT_H_
#define MPPT_H_

#include <stdint.h>
#include <stdbool.h>

#include <devices/power_sensor/power_sensor.h>
#include <drivers/pwm/pwm.h>

#define MPPT_MODULE_NAME    "MPPT"

/**
 * \brief MPPT algorithm types.
 */
typedef enum
{
    MPPT_ALGORITHM_PERTURB_AND_OBSERVE=0,   /**< Perturb and Observe algorithm. */
    MPPT_ALGORITHM_INCREMENTAL_CONDUCTANCE, /**< Incremental Conductance algorithm. */
    MPPT_ALGORITHM_FIXED_DUTY_CYCLE         /**< Fixed duty cycle (no tracking). */
} mppt_algorithm_t;

/**
 * \brief MPPT status.
 */
typedef enum
{
    MPPT_STATUS_IDLE=0,         /**< MPPT is idle. */
    MPPT_STATUS_TRACKING,       /**< MPPT is actively tracking MPP. */
    MPPT_STATUS_MPP_REACHED,    /**< MPPT has reached MPP. */
    MPPT_STATUS_ERROR           /**< MPPT error state. */
} mppt_status_t;

/**
 * \brief MPPT configuration parameters.
 */
typedef struct
{
    pwm_channel_t pwm_channel;              /**< PWM channel for DC-DC converter control. */
    uint32_t pwm_frequency_hz;              /**< PWM frequency in Hz. */
    uint8_t initial_duty_cycle;             /**< Initial duty cycle (0-100%). */
    mppt_algorithm_t algorithm;             /**< MPPT algorithm to use. */
    uint8_t step_size;                      /**< Duty cycle step size for P&O (1-10%). */
    uint16_t update_period_ms;              /**< MPPT update period in milliseconds. */
    power_sensor_measured_device_t sensor;  /**< Power sensor device to monitor. */
} mppt_config_t;

/**
 * \brief MPPT telemetry data.
 */
typedef struct
{
    voltage_t voltage_mV;           /**< Current voltage in millivolts. */
    current_t current_mA;           /**< Current in milliamperes. */
    power_t power_mW;               /**< Current power in milliwatts. */
    uint8_t duty_cycle;             /**< Current duty cycle (0-100%). */
    mppt_status_t status;           /**< MPPT status. */
    uint32_t cycles;                /**< Number of MPPT cycles executed. */
    power_t max_power_mW;           /**< Maximum power achieved. */
} mppt_data_t;

/**
 * \brief MPPT device initialization routine.
 *
 * Initializes the MPPT controller with the given configuration.
 *
 * \param[in] config is the MPPT configuration parameters.
 *
 * \return The status/error code:
 *         - 0: Success
 *         - -1: Error during initialization
 */
int mppt_init(mppt_config_t config);

/**
 * \brief Starts the MPPT control loop.
 *
 * Starts the MPPT task that continuously tracks the maximum power point.
 *
 * \return The status/error code:
 *         - 0: Success
 *         - -1: Error starting MPPT
 */
int mppt_start(void);

/**
 * \brief Stops the MPPT control loop.
 *
 * Stops the MPPT task and holds the current duty cycle.
 *
 * \return The status/error code:
 *         - 0: Success
 *         - -1: Error stopping MPPT
 */
int mppt_stop(void);

/**
 * \brief Manually sets the duty cycle.
 *
 * Sets a fixed duty cycle and disables automatic tracking.
 * Useful for testing or manual control.
 *
 * \param[in] duty_cycle is the desired duty cycle (0-100%).
 *
 * \return The status/error code:
 *         - 0: Success
 *         - -1: Error setting duty cycle
 */
int mppt_set_duty_cycle(uint8_t duty_cycle);

/**
 * \brief Gets current MPPT telemetry data.
 *
 * \param[out] data is a pointer to store the MPPT telemetry data.
 *
 * \return The status/error code:
 *         - 0: Success
 *         - -1: Error reading data
 */
int mppt_get_data(mppt_data_t *data);

/**
 * \brief Resets the MPPT controller.
 *
 * Resets the MPPT to initial state and clears statistics.
 *
 * \return The status/error code:
 *         - 0: Success
 *         - -1: Error resetting MPPT
 */
int mppt_reset(void);

#endif /* MPPT_H_ */

/** \} End of mppt group */
