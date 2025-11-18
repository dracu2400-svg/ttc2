/*
 * mppt.c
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
 * \brief MPPT (Maximum Power Point Tracking) device implementation.
 *
 * \author Gabriel Mariano Marcelino <gabriel.mm8@gmail.com>
 *
 * \version 0.1.0
 *
 * \date 2025/11/18
 *
 * \addtogroup mppt
 * \{
 */

#include <FreeRTOS.h>
#include <task.h>

#include <system/sys_log/sys_log.h>
#include <config/config.h>

#include "mppt.h"

/* MPPT configuration */
static mppt_config_t mppt_config = {0};

/* MPPT telemetry data */
static mppt_data_t mppt_telemetry = {0};

/* MPPT task handle */
static TaskHandle_t mppt_task_handle = NULL;

/* MPPT enabled flag */
static bool mppt_enabled = false;

/* Previous measurements for P&O algorithm */
static power_t prev_power_mW = 0;
static uint8_t prev_duty_cycle = 0;

/* Duty cycle direction for P&O */
static int8_t duty_direction = 1;  /* 1 = increase, -1 = decrease */

/* Minimum and maximum duty cycle limits */
#define MPPT_MIN_DUTY_CYCLE     10
#define MPPT_MAX_DUTY_CYCLE     90

/* Power change threshold for MPP detection (mW) */
#define MPPT_POWER_THRESHOLD    5

/**
 * \brief MPPT task function.
 *
 * This task continuously executes the MPPT algorithm.
 *
 * \param[in] pvParameters is unused.
 *
 * \return None.
 */
static void mppt_task(void *pvParameters);

/**
 * \brief Executes one iteration of the Perturb and Observe algorithm.
 *
 * \return The status/error code.
 */
static int mppt_perturb_and_observe(void);

/**
 * \brief Executes one iteration of the Incremental Conductance algorithm.
 *
 * \return The status/error code.
 */
static int mppt_incremental_conductance(void);

/**
 * \brief Reads sensor data and updates telemetry.
 *
 * \return The status/error code.
 */
static int mppt_update_measurements(void);

int mppt_init(mppt_config_t config)
{
    int err = 0;

    /* Validate configuration */
    if (config.initial_duty_cycle > 100)
    {
    #if defined(CONFIG_DRIVERS_DEBUG_ENABLED) && (CONFIG_DRIVERS_DEBUG_ENABLED == 1)
        sys_log_print_event_from_module(SYS_LOG_ERROR, MPPT_MODULE_NAME, "Invalid initial duty cycle!");
        sys_log_new_line();
    #endif /* CONFIG_DRIVERS_DEBUG_ENABLED */
        return -1;
    }

    if (config.step_size > 10 || config.step_size < 1)
    {
    #if defined(CONFIG_DRIVERS_DEBUG_ENABLED) && (CONFIG_DRIVERS_DEBUG_ENABLED == 1)
        sys_log_print_event_from_module(SYS_LOG_ERROR, MPPT_MODULE_NAME, "Invalid step size (must be 1-10%)!");
        sys_log_new_line();
    #endif /* CONFIG_DRIVERS_DEBUG_ENABLED */
        return -1;
    }

    /* Store configuration */
    mppt_config = config;

    /* Initialize PWM with initial duty cycle */
    pwm_config_t pwm_conf;
    pwm_conf.frequency_hz = config.pwm_frequency_hz;
    pwm_conf.duty_cycle = config.initial_duty_cycle;

    if (pwm_init(config.pwm_channel, pwm_conf) != 0)
    {
    #if defined(CONFIG_DRIVERS_DEBUG_ENABLED) && (CONFIG_DRIVERS_DEBUG_ENABLED == 1)
        sys_log_print_event_from_module(SYS_LOG_ERROR, MPPT_MODULE_NAME, "Failed to initialize PWM!");
        sys_log_new_line();
    #endif /* CONFIG_DRIVERS_DEBUG_ENABLED */
        return -1;
    }

    /* Initialize telemetry */
    mppt_telemetry.duty_cycle = config.initial_duty_cycle;
    mppt_telemetry.status = MPPT_STATUS_IDLE;
    mppt_telemetry.cycles = 0;
    mppt_telemetry.max_power_mW = 0;

    /* Initialize algorithm state */
    prev_duty_cycle = config.initial_duty_cycle;
    prev_power_mW = 0;
    duty_direction = 1;

#if defined(CONFIG_DRIVERS_DEBUG_ENABLED) && (CONFIG_DRIVERS_DEBUG_ENABLED == 1)
    sys_log_print_event_from_module(SYS_LOG_INFO, MPPT_MODULE_NAME, "MPPT initialized successfully");
    sys_log_new_line();
#endif /* CONFIG_DRIVERS_DEBUG_ENABLED */

    return err;
}

int mppt_start(void)
{
    if (mppt_task_handle != NULL)
    {
    #if defined(CONFIG_DRIVERS_DEBUG_ENABLED) && (CONFIG_DRIVERS_DEBUG_ENABLED == 1)
        sys_log_print_event_from_module(SYS_LOG_WARNING, MPPT_MODULE_NAME, "MPPT already running!");
        sys_log_new_line();
    #endif /* CONFIG_DRIVERS_DEBUG_ENABLED */
        return 0;
    }

    /* Create MPPT task */
    if (xTaskCreate(mppt_task, "MPPT", 256, NULL, 3, &mppt_task_handle) != pdPASS)
    {
    #if defined(CONFIG_DRIVERS_DEBUG_ENABLED) && (CONFIG_DRIVERS_DEBUG_ENABLED == 1)
        sys_log_print_event_from_module(SYS_LOG_ERROR, MPPT_MODULE_NAME, "Failed to create MPPT task!");
        sys_log_new_line();
    #endif /* CONFIG_DRIVERS_DEBUG_ENABLED */
        return -1;
    }

    mppt_enabled = true;
    mppt_telemetry.status = MPPT_STATUS_TRACKING;

#if defined(CONFIG_DRIVERS_DEBUG_ENABLED) && (CONFIG_DRIVERS_DEBUG_ENABLED == 1)
    sys_log_print_event_from_module(SYS_LOG_INFO, MPPT_MODULE_NAME, "MPPT started");
    sys_log_new_line();
#endif /* CONFIG_DRIVERS_DEBUG_ENABLED */

    return 0;
}

int mppt_stop(void)
{
    if (mppt_task_handle == NULL)
    {
        return 0;
    }

    mppt_enabled = false;

    /* Delete MPPT task */
    vTaskDelete(mppt_task_handle);
    mppt_task_handle = NULL;

    mppt_telemetry.status = MPPT_STATUS_IDLE;

#if defined(CONFIG_DRIVERS_DEBUG_ENABLED) && (CONFIG_DRIVERS_DEBUG_ENABLED == 1)
    sys_log_print_event_from_module(SYS_LOG_INFO, MPPT_MODULE_NAME, "MPPT stopped");
    sys_log_new_line();
#endif /* CONFIG_DRIVERS_DEBUG_ENABLED */

    return 0;
}

int mppt_set_duty_cycle(uint8_t duty_cycle)
{
    if (duty_cycle > 100)
    {
        return -1;
    }

    /* Stop MPPT tracking if running */
    bool was_running = (mppt_task_handle != NULL);
    if (was_running)
    {
        mppt_stop();
    }

    /* Set duty cycle */
    if (pwm_set_duty_cycle(mppt_config.pwm_channel, duty_cycle) != 0)
    {
        return -1;
    }

    mppt_telemetry.duty_cycle = duty_cycle;

    return 0;
}

int mppt_get_data(mppt_data_t *data)
{
    if (data == NULL)
    {
        return -1;
    }

    *data = mppt_telemetry;

    return 0;
}

int mppt_reset(void)
{
    /* Stop MPPT if running */
    mppt_stop();

    /* Reset telemetry */
    mppt_telemetry.cycles = 0;
    mppt_telemetry.max_power_mW = 0;
    mppt_telemetry.status = MPPT_STATUS_IDLE;

    /* Reset algorithm state */
    prev_power_mW = 0;
    prev_duty_cycle = mppt_config.initial_duty_cycle;
    duty_direction = 1;

    /* Reset to initial duty cycle */
    pwm_set_duty_cycle(mppt_config.pwm_channel, mppt_config.initial_duty_cycle);
    mppt_telemetry.duty_cycle = mppt_config.initial_duty_cycle;

#if defined(CONFIG_DRIVERS_DEBUG_ENABLED) && (CONFIG_DRIVERS_DEBUG_ENABLED == 1)
    sys_log_print_event_from_module(SYS_LOG_INFO, MPPT_MODULE_NAME, "MPPT reset");
    sys_log_new_line();
#endif /* CONFIG_DRIVERS_DEBUG_ENABLED */

    return 0;
}

static void mppt_task(void *pvParameters)
{
    TickType_t last_wake_time = xTaskGetTickCount();

    while (mppt_enabled)
    {
        /* Update measurements */
        if (mppt_update_measurements() != 0)
        {
            mppt_telemetry.status = MPPT_STATUS_ERROR;
            vTaskDelay(pdMS_TO_TICKS(mppt_config.update_period_ms));
            continue;
        }

        /* Execute MPPT algorithm */
        int result = 0;
        switch (mppt_config.algorithm)
        {
            case MPPT_ALGORITHM_PERTURB_AND_OBSERVE:
                result = mppt_perturb_and_observe();
                break;

            case MPPT_ALGORITHM_INCREMENTAL_CONDUCTANCE:
                result = mppt_incremental_conductance();
                break;

            case MPPT_ALGORITHM_FIXED_DUTY_CYCLE:
                /* No action - maintain fixed duty cycle */
                mppt_telemetry.status = MPPT_STATUS_MPP_REACHED;
                break;

            default:
                mppt_telemetry.status = MPPT_STATUS_ERROR;
                break;
        }

        if (result == 0)
        {
            mppt_telemetry.cycles++;
        }

        /* Update max power */
        if (mppt_telemetry.power_mW > mppt_telemetry.max_power_mW)
        {
            mppt_telemetry.max_power_mW = mppt_telemetry.power_mW;
        }

        /* Wait for next iteration */
        vTaskDelayUntil(&last_wake_time, pdMS_TO_TICKS(mppt_config.update_period_ms));
    }

    /* Task cleanup */
    vTaskDelete(NULL);
}

static int mppt_update_measurements(void)
{
    int err = 0;

    /* Read voltage (in mV) */
    voltage_t shunt_volt, bus_volt;
    if (power_sensor_read_voltage(mppt_config.sensor, POWER_SENSOR_MILI_SCALE,
                                   POWER_SENSOR_MILI_SCALE, &shunt_volt, &bus_volt) != 0)
    {
        return -1;
    }
    mppt_telemetry.voltage_mV = bus_volt;

    /* Read current (in mA) */
    if (power_sensor_read_current(mppt_config.sensor, POWER_SENSOR_MILI_SCALE,
                                   &mppt_telemetry.current_mA) != 0)
    {
        return -1;
    }

    /* Read power (in mW) */
    if (power_sensor_read_power(mppt_config.sensor, POWER_SENSOR_MILI_SCALE,
                                &mppt_telemetry.power_mW) != 0)
    {
        return -1;
    }

    return err;
}

static int mppt_perturb_and_observe(void)
{
    int err = 0;
    uint8_t current_duty = mppt_telemetry.duty_cycle;
    power_t current_power = mppt_telemetry.power_mW;

    /* Perturb and Observe Algorithm:
     * 1. Measure current power
     * 2. Compare with previous power
     * 3. If power increased, continue in same direction
     * 4. If power decreased, reverse direction
     * 5. Adjust duty cycle
     */

    /* First iteration - just store values */
    if (mppt_telemetry.cycles == 0)
    {
        prev_power_mW = current_power;
        prev_duty_cycle = current_duty;
        mppt_telemetry.status = MPPT_STATUS_TRACKING;
        return 0;
    }

    /* Calculate power change */
    int32_t delta_power = (int32_t)current_power - (int32_t)prev_power_mW;

    /* Check if we're at MPP (power change is minimal) */
    if ((delta_power > -MPPT_POWER_THRESHOLD) && (delta_power < MPPT_POWER_THRESHOLD))
    {
        mppt_telemetry.status = MPPT_STATUS_MPP_REACHED;
        /* Stay at current duty cycle */
        prev_power_mW = current_power;
        return 0;
    }

    mppt_telemetry.status = MPPT_STATUS_TRACKING;

    /* Determine direction based on power change */
    if (delta_power > 0)
    {
        /* Power increased - continue in same direction */
        /* duty_direction stays the same */
    }
    else
    {
        /* Power decreased - reverse direction */
        duty_direction = -duty_direction;
    }

    /* Calculate new duty cycle */
    int16_t new_duty = (int16_t)current_duty + (duty_direction * mppt_config.step_size);

    /* Limit duty cycle to safe range */
    if (new_duty < MPPT_MIN_DUTY_CYCLE)
    {
        new_duty = MPPT_MIN_DUTY_CYCLE;
        duty_direction = 1;  /* Reverse direction */
    }
    else if (new_duty > MPPT_MAX_DUTY_CYCLE)
    {
        new_duty = MPPT_MAX_DUTY_CYCLE;
        duty_direction = -1;  /* Reverse direction */
    }

    /* Update duty cycle */
    if (pwm_set_duty_cycle(mppt_config.pwm_channel, (uint8_t)new_duty) != 0)
    {
        return -1;
    }

    /* Store current values for next iteration */
    prev_power_mW = current_power;
    prev_duty_cycle = current_duty;
    mppt_telemetry.duty_cycle = (uint8_t)new_duty;

    return err;
}

static int mppt_incremental_conductance(void)
{
    /* Incremental Conductance Algorithm:
     * The algorithm is based on the fact that at MPP: dP/dV = 0
     * Which translates to: dI/dV = -I/V
     *
     * This is a more complex algorithm that requires tracking voltage
     * and current changes. For now, we'll implement a simplified version.
     */

    /* TODO: Implement full Incremental Conductance algorithm */
    /* For now, fall back to P&O */
    return mppt_perturb_and_observe();
}

/** \} End of mppt group */
