# MPPT (Maximum Power Point Tracking) Firmware Implementation

## Overview

This document provides a comprehensive explanation of the MPPT (Maximum Power Point Tracking) implementation in the TTC 2.0 firmware. MPPT is a critical feature for optimizing power extraction from solar panels or other DC power sources by dynamically adjusting the operating point to maximize power output.

## Table of Contents

1. [Architecture Overview](#architecture-overview)
2. [Hardware Components](#hardware-components)
3. [Software Architecture](#software-architecture)
4. [MPPT Algorithms](#mppt-algorithms)
5. [Implementation Details](#implementation-details)
6. [Usage Guide](#usage-guide)
7. [Configuration Parameters](#configuration-parameters)
8. [Performance Optimization](#performance-optimization)
9. [Troubleshooting](#troubleshooting)

---

## Architecture Overview

The MPPT system in TTC 2.0 consists of three main layers:

```
┌─────────────────────────────────────────────┐
│         Application Layer (MPPT Task)        │
│  - Algorithm execution (P&O, InCond)         │
│  - Decision making                           │
│  - Telemetry management                      │
└─────────────────────────────────────────────┘
                      ↓
┌─────────────────────────────────────────────┐
│         Device Layer (MPPT Device)           │
│  - MPPT control logic                        │
│  - State management                          │
│  - Interface abstraction                     │
└─────────────────────────────────────────────┘
                      ↓
┌──────────────────────┬──────────────────────┐
│   Driver Layer       │   Driver Layer       │
│   (PWM Driver)       │   (Power Sensor)     │
│  - Duty cycle ctrl   │  - V, I, P measurement│
└──────────────────────┴──────────────────────┘
                      ↓
┌─────────────────────────────────────────────┐
│         Hardware Abstraction Layer (HAL)     │
│  - Timer_B (PWM generation)                  │
│  - I2C (INA22x communication)                │
└─────────────────────────────────────────────┘
```

---

## Hardware Components

### 1. DC-DC Converter

The MPPT system controls a DC-DC buck or boost converter using PWM signals. The converter steps up or down the solar panel voltage to match the load requirements while operating at the maximum power point.

**Key Parameters:**
- PWM Frequency: Typically 20-100 kHz
- Duty Cycle Range: 10-90% (configurable safety limits)
- Output Voltage: Depends on converter topology

### 2. Power Sensor (INA226)

The INA226 is a high-precision power monitor that measures:
- **Bus Voltage**: Solar panel voltage (mV resolution)
- **Shunt Voltage**: Voltage across current sense resistor
- **Current**: Calculated from shunt voltage (mA resolution)
- **Power**: Calculated as V × I (mW resolution)

**I2C Interface:**
- 7-bit address: Configurable (typically 0x40-0x4F)
- Operating frequency: Up to 400 kHz (Fast Mode)
- Conversion time: Configurable (140 μs to 8.244 ms)

### 3. PWM Output (Timer_B)

The MSP430 Timer_B peripheral generates the PWM signal:
- **Base Timer**: Timer_B0
- **Compare Channels**: 7 channels available (CCR0-CCR6)
- **Clock Source**: SMCLK (Sub-Main Clock)
- **Resolution**: 16-bit (65,536 possible duty cycles)

---

## Software Architecture

### Driver Layer

#### PWM Driver (`firmware/drivers/pwm/`)

The PWM driver provides a high-level abstraction over the Timer_B hardware module.

**Key Functions:**
```c
int pwm_init(pwm_channel_t channel, pwm_config_t config);
int pwm_set_duty_cycle(pwm_channel_t channel, uint8_t duty_cycle);
int pwm_stop(pwm_channel_t channel);
uint8_t pwm_get_duty_cycle(pwm_channel_t channel);
```

**Features:**
- Supports 7 independent PWM channels
- Automatic frequency calculation based on SMCLK
- Duty cycle range: 0-100% (percentage-based interface)
- Real-time duty cycle updates without glitches

**Implementation Details:**
- Uses Timer_B in UP mode for PWM generation
- Output mode: RESET/SET (produces clean PWM waveforms)
- Period calculation: `period = SMCLK_freq / desired_freq`
- Duty calculation: `duty_value = (period × duty_percent) / 100`

#### Power Sensor Interface (`firmware/devices/power_sensor/`)

Wraps the INA22x driver for convenient power measurements.

**Key Functions:**
```c
int power_sensor_init(void);
int power_sensor_read(power_sensor_measured_device_t device,
                      power_sensor_data_t *data);
int power_sensor_read_voltage(power_sensor_measured_device_t device,
                               power_sensor_scale_t shunt_scale,
                               power_sensor_scale_t bus_scale,
                               voltage_t *shunt_volt,
                               voltage_t *bus_volt);
int power_sensor_read_current(power_sensor_measured_device_t device,
                               power_sensor_scale_t scale,
                               current_t *curr);
int power_sensor_read_power(power_sensor_measured_device_t device,
                             power_sensor_scale_t scale,
                             power_t *pwr);
```

**Supported Scales:**
- `POWER_SENSOR_MICRO_SCALE`: Measurements in μV, μA, μW
- `POWER_SENSOR_MILI_SCALE`: Measurements in mV, mA, mW

### Device Layer

#### MPPT Device (`firmware/devices/mppt/`)

The MPPT device implements the complete MPPT control system.

**Data Structures:**

```c
typedef struct {
    pwm_channel_t pwm_channel;              // PWM output channel
    uint32_t pwm_frequency_hz;              // PWM frequency
    uint8_t initial_duty_cycle;             // Starting duty cycle
    mppt_algorithm_t algorithm;             // P&O or InCond
    uint8_t step_size;                      // Perturbation step (1-10%)
    uint16_t update_period_ms;              // Control loop period
    power_sensor_measured_device_t sensor;  // Power sensor to monitor
} mppt_config_t;

typedef struct {
    voltage_t voltage_mV;       // Current voltage
    current_t current_mA;       // Current current
    power_t power_mW;           // Current power
    uint8_t duty_cycle;         // Current duty cycle
    mppt_status_t status;       // MPPT state
    uint32_t cycles;            // Iteration count
    power_t max_power_mW;       // Peak power achieved
} mppt_data_t;
```

**Key Functions:**
```c
int mppt_init(mppt_config_t config);
int mppt_start(void);
int mppt_stop(void);
int mppt_set_duty_cycle(uint8_t duty_cycle);
int mppt_get_data(mppt_data_t *data);
int mppt_reset(void);
```

---

## MPPT Algorithms

### 1. Perturb and Observe (P&O)

The Perturb and Observe algorithm is the most widely used MPPT technique due to its simplicity and effectiveness.

#### Algorithm Flow

```
┌─────────────────────────────────────────────┐
│ 1. Measure Current Power (P_now)            │
└──────────────────┬──────────────────────────┘
                   ↓
┌─────────────────────────────────────────────┐
│ 2. Calculate ΔP = P_now - P_prev            │
└──────────────────┬──────────────────────────┘
                   ↓
           ┌───────┴───────┐
           │  |ΔP| < ε ?   │  ε = power threshold
           └───────┬───────┘
              Yes  │  No
                   ↓
         ┌─────────┴─────────┐
         │ MPP Reached!       │
         │ Maintain duty cycle│
         └────────────────────┘
                   ↓
         ┌─────────┴─────────┐
         │   ΔP > 0 ?        │
         └─────────┬─────────┘
              Yes  │  No
                   ↓             ↓
         ┌─────────┴──┐    ┌────┴─────────┐
         │ Continue    │    │ Reverse      │
         │ direction   │    │ direction    │
         └─────────────┘    └──────────────┘
                   ↓
         ┌─────────┴─────────┐
         │ Duty += direction  │
         │      × step_size   │
         └────────────────────┘
                   ↓
         ┌─────────┴─────────┐
         │ Limit duty to      │
         │ [min_duty, max_duty]│
         └────────────────────┘
                   ↓
         ┌─────────┴─────────┐
         │ Update PWM         │
         └────────────────────┘
                   ↓
         ┌─────────┴─────────┐
         │ Store P_prev = P_now│
         └────────────────────┘
```

#### Mathematical Representation

The P&O algorithm is based on the power-voltage characteristic of solar panels:

```
P = V × I

dP/dV > 0  →  Operating left of MPP  →  Increase duty cycle (boost) / Decrease (buck)
dP/dV < 0  →  Operating right of MPP →  Decrease duty cycle (boost) / Increase (buck)
dP/dV ≈ 0  →  At MPP                 →  Maintain duty cycle
```

#### Implementation Code

```c
static int mppt_perturb_and_observe(void)
{
    uint8_t current_duty = mppt_telemetry.duty_cycle;
    power_t current_power = mppt_telemetry.power_mW;

    // Calculate power change
    int32_t delta_power = current_power - prev_power_mW;

    // Check if at MPP (power change is minimal)
    if (abs(delta_power) < MPPT_POWER_THRESHOLD) {
        mppt_telemetry.status = MPPT_STATUS_MPP_REACHED;
        return 0;  // Stay at current duty cycle
    }

    // Determine direction
    if (delta_power > 0) {
        // Power increased - continue same direction
    } else {
        // Power decreased - reverse direction
        duty_direction = -duty_direction;
    }

    // Calculate new duty cycle
    int16_t new_duty = current_duty + (duty_direction * step_size);

    // Limit to safe range
    new_duty = CLAMP(new_duty, MIN_DUTY, MAX_DUTY);

    // Update PWM
    pwm_set_duty_cycle(pwm_channel, new_duty);

    // Store for next iteration
    prev_power_mW = current_power;
    mppt_telemetry.duty_cycle = new_duty;

    return 0;
}
```

#### Advantages
- Simple implementation
- Low computational requirements
- Works well in stable conditions
- No need for panel characteristics knowledge

#### Disadvantages
- Oscillates around MPP (never perfectly stable)
- Can get confused during rapid irradiance changes
- Efficiency depends on step size selection

#### Parameter Tuning

**Step Size Selection:**
- **Small steps (1-2%)**: More accurate MPP tracking, slower response
- **Large steps (5-10%)**: Faster response, more oscillation, lower efficiency
- **Recommended**: 2-3% for most applications

**Update Period:**
- **Fast (50-100 ms)**: Quick response to changes, more oscillation
- **Slow (500-1000 ms)**: Stable operation, slower response
- **Recommended**: 200-300 ms for solar applications

### 2. Incremental Conductance (InCond)

The Incremental Conductance algorithm provides better performance than P&O in rapidly changing conditions.

#### Algorithm Principle

Based on the derivative of power with respect to voltage:

```
dP/dV = d(V×I)/dV = I + V×(dI/dV)

At MPP: dP/dV = 0
Therefore: dI/dV = -I/V

Left of MPP:  dI/dV > -I/V  →  Increase voltage
Right of MPP: dI/dV < -I/V  →  Decrease voltage
At MPP:       dI/dV = -I/V  →  Maintain voltage
```

#### Implementation Status

The current firmware includes a placeholder for Incremental Conductance:

```c
static int mppt_incremental_conductance(void)
{
    /* TODO: Implement full Incremental Conductance algorithm */
    /* For now, fall back to P&O */
    return mppt_perturb_and_observe();
}
```

**To implement:**
1. Track previous voltage and current
2. Calculate ΔI and ΔV
3. Compare dI/dV with -I/V
4. Adjust duty cycle based on comparison

### 3. Fixed Duty Cycle

For testing or specific operating conditions, a fixed duty cycle mode is available:

```c
mppt_config.algorithm = MPPT_ALGORITHM_FIXED_DUTY_CYCLE;
```

This mode maintains a constant duty cycle without tracking.

---

## Implementation Details

### Task Structure

The MPPT runs as a FreeRTOS task with configurable priority:

```c
static void mppt_task(void *pvParameters)
{
    TickType_t last_wake_time = xTaskGetTickCount();

    while (mppt_enabled) {
        // 1. Update measurements from power sensor
        mppt_update_measurements();

        // 2. Execute selected MPPT algorithm
        switch (mppt_config.algorithm) {
            case MPPT_ALGORITHM_PERTURB_AND_OBSERVE:
                mppt_perturb_and_observe();
                break;
            case MPPT_ALGORITHM_INCREMENTAL_CONDUCTANCE:
                mppt_incremental_conductance();
                break;
            case MPPT_ALGORITHM_FIXED_DUTY_CYCLE:
                // No action
                break;
        }

        // 3. Update statistics
        mppt_telemetry.cycles++;
        if (current_power > max_power) {
            max_power = current_power;
        }

        // 4. Wait for next iteration (precise timing)
        vTaskDelayUntil(&last_wake_time,
                        pdMS_TO_TICKS(update_period_ms));
    }
}
```

### State Machine

```
┌─────────┐
│  IDLE   │
└────┬────┘
     │ mppt_start()
     ↓
┌─────────┐
│TRACKING │←────┐
└────┬────┘     │
     │          │ Power changed
     │          │
     ↓          │
┌──────────┐   │
│MPP_REACHED│──┘
└────┬──────┘
     │ mppt_stop()
     ↓
┌─────────┐
│  IDLE   │
└─────────┘
```

### Safety Limits

The implementation includes several safety mechanisms:

1. **Duty Cycle Limits**
   ```c
   #define MPPT_MIN_DUTY_CYCLE     10  // Prevent undervoltage
   #define MPPT_MAX_DUTY_CYCLE     90  // Prevent overvoltage
   ```

2. **Error Handling**
   - Sensor read failures → maintain current duty cycle
   - PWM update failures → enter ERROR state
   - Invalid configurations → reject at init

3. **Boundary Conditions**
   ```c
   if (new_duty < MPPT_MIN_DUTY_CYCLE) {
       new_duty = MPPT_MIN_DUTY_CYCLE;
       duty_direction = 1;  // Reverse direction
   }
   ```

---

## Usage Guide

### Basic Initialization

```c
#include <devices/mppt/mppt.h>

// Configure MPPT
mppt_config_t mppt_conf = {
    .pwm_channel = PWM_CHANNEL_1,
    .pwm_frequency_hz = 50000,              // 50 kHz PWM
    .initial_duty_cycle = 50,               // Start at 50%
    .algorithm = MPPT_ALGORITHM_PERTURB_AND_OBSERVE,
    .step_size = 2,                         // 2% steps
    .update_period_ms = 250,                // 250 ms updates
    .sensor = POWER_SENSOR_UC               // Monitor uC power
};

// Initialize MPPT
if (mppt_init(mppt_conf) != 0) {
    // Handle error
    sys_log_print_event_from_module(SYS_LOG_ERROR, "Main",
                                    "MPPT init failed!");
}

// Start MPPT tracking
if (mppt_start() != 0) {
    // Handle error
    sys_log_print_event_from_module(SYS_LOG_ERROR, "Main",
                                    "MPPT start failed!");
}
```

### Reading Telemetry

```c
mppt_data_t mppt_data;

if (mppt_get_data(&mppt_data) == 0) {
    printf("Voltage: %u mV\n", mppt_data.voltage_mV);
    printf("Current: %u mA\n", mppt_data.current_mA);
    printf("Power: %u mW\n", mppt_data.power_mW);
    printf("Duty Cycle: %u%%\n", mppt_data.duty_cycle);
    printf("Status: %u\n", mppt_data.status);
    printf("Cycles: %lu\n", mppt_data.cycles);
    printf("Max Power: %u mW\n", mppt_data.max_power_mW);
}
```

### Manual Control

```c
// Stop automatic tracking
mppt_stop();

// Set manual duty cycle
mppt_set_duty_cycle(75);  // 75% duty cycle

// Resume automatic tracking
mppt_start();
```

### Reset and Reconfigure

```c
// Reset to initial state
mppt_reset();

// Reconfigure (requires stop first)
mppt_stop();
mppt_init(new_config);
mppt_start();
```

---

## Configuration Parameters

### PWM Frequency Selection

| Application | Frequency | Rationale |
|-------------|-----------|-----------|
| Small converters | 20-50 kHz | Lower switching losses |
| Medium converters | 50-100 kHz | Balance efficiency/size |
| High-frequency | 100-200 kHz | Smaller magnetics |

**Formula:**
```
Max_Frequency = SMCLK_Frequency / (2 × Min_Duty_Cycle_Steps)
```

For 16-bit timer at 8 MHz SMCLK:
```
Max_Frequency ≈ 8,000,000 / (2 × 256) ≈ 15.6 kHz (with 8-bit duty resolution)
Max_Frequency ≈ 8,000,000 / (2 × 1024) ≈ 3.9 kHz (with 10-bit duty resolution)
```

### Step Size Guidelines

| Condition | Recommended Step | Reasoning |
|-----------|-----------------|-----------|
| Stable irradiance | 1-2% | Minimize oscillation |
| Variable irradiance | 3-5% | Track changes faster |
| Very dynamic | 5-10% | Maximum responsiveness |
| Testing | 10% | Quick MPP search |

### Update Period Guidelines

| Condition | Period | Reasoning |
|-----------|--------|-----------|
| Fast-changing PV | 50-100 ms | Track irradiance changes |
| Normal operation | 200-300 ms | Balance stability/response |
| Slow operation | 500-1000 ms | Maximum stability |
| Battery charging | 1000+ ms | Avoid over-adjustment |

---

## Performance Optimization

### 1. Reducing Oscillation

**Problem**: P&O oscillates around MPP, wasting energy.

**Solutions**:
- Use smaller step sizes
- Implement adaptive step sizing
- Add dead zone around MPP
- Increase update period

**Adaptive Step Size Example**:
```c
// Large steps far from MPP, small steps near MPP
if (abs(delta_power) > 100) {
    step_size = 5;  // Large step
} else if (abs(delta_power) > 20) {
    step_size = 2;  // Medium step
} else {
    step_size = 1;  // Fine-tune
}
```

### 2. Improving Response Time

**Problem**: Slow response to irradiance changes.

**Solutions**:
- Decrease update period
- Increase step size
- Implement two-stage tracking (coarse + fine)
- Monitor rate of power change

**Two-Stage Tracking**:
```c
// Coarse tracking: large steps until close to MPP
if (mppt_telemetry.status != MPPT_STATUS_MPP_REACHED) {
    step_size = 5;
    update_period = 100;
}
// Fine tracking: small steps around MPP
else {
    step_size = 1;
    update_period = 300;
}
```

### 3. Handling Sensor Noise

**Problem**: Noisy measurements cause erratic behavior.

**Solutions**:
- Average multiple samples
- Implement low-pass filtering
- Use INA226 averaging feature
- Ignore small power changes

**Moving Average Filter**:
```c
#define FILTER_SIZE 4
static power_t power_history[FILTER_SIZE] = {0};
static uint8_t filter_index = 0;

power_t filter_power(power_t new_power) {
    power_history[filter_index] = new_power;
    filter_index = (filter_index + 1) % FILTER_SIZE;

    uint32_t sum = 0;
    for (int i = 0; i < FILTER_SIZE; i++) {
        sum += power_history[i];
    }
    return sum / FILTER_SIZE;
}
```

### 4. Efficiency Maximization

**Tracking Efficiency**:
```
η_mppt = (P_actual / P_mpp) × 100%
```

Target: 95-99% efficiency

**Factors affecting efficiency**:
- Step size: Smaller = higher efficiency
- Update period: Longer = higher efficiency
- Algorithm: InCond > P&O for dynamic conditions
- Measurement accuracy: Better sensor = better tracking

---

## Troubleshooting

### Problem: MPPT Not Tracking

**Symptoms**: Duty cycle stays constant, no MPP search.

**Possible Causes**:
1. MPPT task not started
2. Algorithm set to FIXED_DUTY_CYCLE
3. Task blocked/suspended
4. Power measurements failing

**Debug Steps**:
```c
// Check task status
if (mppt_task_handle == NULL) {
    sys_log_print_event_from_module(SYS_LOG_ERROR, "Debug",
                                    "MPPT task not created!");
}

// Check measurements
mppt_data_t data;
mppt_get_data(&data);
if (data.power_mW == 0) {
    sys_log_print_event_from_module(SYS_LOG_ERROR, "Debug",
                                    "No power measurements!");
}

// Check configuration
if (mppt_config.algorithm == MPPT_ALGORITHM_FIXED_DUTY_CYCLE) {
    sys_log_print_event_from_module(SYS_LOG_WARNING, "Debug",
                                    "Using fixed duty cycle mode!");
}
```

### Problem: Excessive Oscillation

**Symptoms**: Duty cycle rapidly changes, power fluctuates.

**Solutions**:
1. Reduce step size
2. Increase update period
3. Add power change threshold
4. Implement averaging

### Problem: Wrong Direction

**Symptoms**: MPPT moves away from MPP, power decreases.

**Possible Causes**:
1. Incorrect converter topology configuration
2. Wrong duty cycle polarity
3. Sensor reading errors

**Fix for Buck Converter**:
```c
// For buck: increasing duty increases voltage
if (delta_power > 0 && delta_voltage > 0) {
    duty_direction = 1;  // Continue increasing
}
```

**Fix for Boost Converter**:
```c
// For boost: increasing duty decreases input voltage
if (delta_power > 0 && delta_voltage < 0) {
    duty_direction = 1;  // Continue increasing
}
```

### Problem: Slow Response

**Symptoms**: Takes too long to reach MPP after changes.

**Solutions**:
1. Increase step size
2. Decrease update period
3. Implement adaptive step sizing
4. Use faster sensor conversion times

### Problem: Sensor Read Failures

**Symptoms**: STATUS_ERROR, no telemetry updates.

**Debug**:
```c
// Test power sensor directly
power_sensor_data_t pwr_data;
int result = power_sensor_read(POWER_SENSOR_UC, &pwr_data);
if (result != 0) {
    sys_log_print_event_from_module(SYS_LOG_ERROR, "Debug",
                                    "Power sensor read failed!");
    // Check I2C bus, sensor power, connections
}
```

---

## Advanced Topics

### Solar Panel I-V Characteristics

Understanding the solar panel characteristics helps optimize MPPT:

```
     I (Current)
     ^
Isc  |  ╱────────┐
     | ╱          │
     |╱           │ Operating point
     |            ●
     |             ╲
     |              ╲
   0 └───────────────●──────> V (Voltage)
                    Voc

MPP is approximately at:
V_mpp ≈ 0.76 × Voc
I_mpp ≈ 0.90 × Isc
P_mpp = V_mpp × I_mpp
```

### Temperature Effects

Solar panel MPP voltage decreases with temperature:
```
ΔV_mpp ≈ -0.5% / °C
```

**Adaptive Tracking**:
- Monitor panel temperature if sensor available
- Adjust search range based on temperature
- Compensate Voc estimation

### Partial Shading

Under partial shading, multiple local maxima can exist:

**Solution**: Periodic global MPP scan
```c
void mppt_global_scan(void) {
    uint8_t duty;
    power_t max_power = 0;
    uint8_t best_duty = 0;

    // Sweep entire duty cycle range
    for (duty = MIN_DUTY; duty <= MAX_DUTY; duty += 10) {
        pwm_set_duty_cycle(pwm_channel, duty);
        vTaskDelay(pdMS_TO_TICKS(100));  // Settle time

        mppt_update_measurements();
        if (mppt_telemetry.power_mW > max_power) {
            max_power = mppt_telemetry.power_mW;
            best_duty = duty;
        }
    }

    // Set to best point and resume normal tracking
    pwm_set_duty_cycle(pwm_channel, best_duty);
}
```

Run global scan:
- On startup
- Periodically (e.g., every 30 minutes)
- When significant power drop detected

---

## References

### Related Files

- **PWM Driver**: `firmware/drivers/pwm/pwm.{c,h}`
- **MPPT Device**: `firmware/devices/mppt/mppt.{c,h}`
- **Power Sensor**: `firmware/devices/power_sensor/power_sensor.{c,h}`
- **INA22x Driver**: `firmware/drivers/ina22x/ina22x.{c,h}`
- **Timer HAL**: `firmware/hal/timer_b.{c,h}`

### Recommended Reading

1. "Maximum Power Point Tracking Algorithms for Photovoltaic Applications" - Comparison of MPPT techniques
2. "Perturb and Observe MPPT Algorithm" - Detailed P&O analysis
3. INA226 Datasheet - Texas Instruments power monitor specifications
4. MSP430F6659 User's Guide - Timer_B detailed documentation

### Parameter Quick Reference

| Parameter | Symbol | Typical Value | Range |
|-----------|--------|---------------|-------|
| PWM Frequency | f_pwm | 50 kHz | 20-100 kHz |
| Step Size | Δd | 2% | 1-10% |
| Update Period | T_update | 250 ms | 50-1000 ms |
| Min Duty Cycle | d_min | 10% | 5-20% |
| Max Duty Cycle | d_max | 90% | 80-95% |
| Power Threshold | ε | 5 mW | 1-50 mW |

---

## Revision History

| Version | Date | Author | Description |
|---------|------|--------|-------------|
| 0.1.0 | 2025-11-18 | Gabriel Mariano Marcelino | Initial implementation |

---

**End of Document**
