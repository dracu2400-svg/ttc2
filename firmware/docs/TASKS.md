# TTC 2.0 FreeRTOS Tasks Documentation

## Overview

The TTC 2.0 firmware uses FreeRTOS v10.2.1 for real-time multitasking. This document describes all tasks, their priorities, responsibilities, and interactions.

---

## Task Overview

### Task Summary Table

| Task Name | Priority | Stack Size | Period/Trigger | File |
|-----------|----------|------------|----------------|------|
| startup | 4 (Highest) | 512 words | Once at boot | startup.c |
| watchdog_reset | 3 (High) | 256 words | 500 ms | watchdog_reset.c |
| uplink_manager | 3 (High) | 512 words | Event-driven | uplink_manager.c |
| downlink_manager | 3 (High) | 512 words | Event-driven | downlink_manager.c |
| obdh_server | 3 (High) | 512 words | Event-driven | obdh_server.c |
| eps_server | 3 (High) | 512 words | Event-driven | eps_server.c |
| antenna_deployment | 4 (Critical) | 512 words | Event (once) | antenna_deployment.c |
| time_control | 2 (Medium) | 256 words | 1 second | time_control.c |
| read_sensors | 2 (Medium) | 512 words | 10 seconds | read_sensors.c |
| radio_reset | 2 (Medium) | 256 words | Event-driven | radio_reset.c |
| heartbeat | 1 (Low) | 256 words | 1 second | heartbeat.c |
| system_reset | 4 (Critical) | 256 words | Event (once) | system_reset.c |
| IDLE | 0 (Idle) | 128 words | Always ready | FreeRTOS |

**Priority Levels:**
- 0: Idle task (lowest)
- 1: Low priority
- 2: Medium priority
- 3: High priority
- 4: Critical priority

---

## Detailed Task Descriptions

### 1. Startup Task

**File:** `/firmware/app/tasks/startup.c`

**Purpose:** Initializes all firmware subsystems during boot sequence.

**Priority:** 4 (Highest)

**Stack Size:** 512 words (2 KB)

**Execution:** Runs once at system startup, then deletes itself.

#### Responsibilities

1. Initialize clocks (80 MHz PLL configuration)
2. Initialize all peripheral drivers (GPIO, SPI, I2C, UART, ADC)
3. Initialize device drivers (Radio, Sensors, Watchdog)
4. Read reset cause and increment reset counter
5. Initialize OBDH and EPS interfaces
6. Create all other FreeRTOS tasks and queues
7. Start FreeRTOS scheduler

#### Initialization Sequence

```
Power-On Reset
     ↓
Reset Handler (startup_stm32l476xx.s)
     ↓
SystemInit() - Basic clock setup
     ↓
__libc_init_array() - C++ constructors
     ↓
main()
     ↓
clocks_setup() - Configure 80 MHz PLL
     ↓
gpio_init() - Initialize GPIO pins
     ↓
spi_init() - Initialize SPI for radio
     ↓
i2c_init() - Initialize I2C for sensors
     ↓
uart_init() - Initialize UART for OBDH/EPS
     ↓
radio_init() - Initialize radio module
     ↓
sensor_init() - Initialize sensors
     ↓
watchdog_init() - Initialize external watchdog
     ↓
system_reset_count() - Read/update reset counter
     ↓
Create all tasks
     ↓
vTaskStartScheduler()
     ↓
[Startup task deletes itself]
     ↓
Other tasks begin execution
```

#### Error Handling

If any initialization fails:
1. Log error via debug UART
2. Set error LED pattern
3. Continue with remaining initialization
4. Set degraded mode flag

---

### 2. Watchdog Reset Task

**File:** `/firmware/app/tasks/watchdog_reset.c`

**Purpose:** Periodically reset the external watchdog timer to prevent system reset.

**Priority:** 3 (High)

**Stack Size:** 256 words (1 KB)

**Execution:** Periodic, every 500 ms

#### Responsibilities

1. Toggle watchdog WDI (Watchdog Input) pin
2. Monitor task execution health
3. Detect and report task failures

#### Pseudocode

```c
void watchdog_reset_task(void *pvParameters)
{
    TickType_t xLastWakeTime = xTaskGetTickCount();
    const TickType_t xFrequency = pdMS_TO_TICKS(500);  /* 500 ms */

    while (1)
    {
        /* Wait for next cycle */
        vTaskDelayUntil(&xLastWakeTime, xFrequency);

        /* Toggle WDI pin to reset watchdog */
        gpio_toggle(GPIO_PIN_WDI);

        /* Optional: Check task health */
        check_task_health();
    }
}
```

#### Watchdog Configuration

- **IC**: TPS382x series
- **Timeout**: 1.6 seconds (typical)
- **Reset Pulse**: 200 ms
- **WDI Toggle Frequency**: 500 ms (< 1.6s timeout)

---

### 3. Uplink Manager Task

**File:** `/firmware/app/tasks/uplink_manager.c`

**Purpose:** Process received telecommands from ground station.

**Priority:** 3 (High)

**Stack Size:** 512 words (2 KB)

**Execution:** Event-driven (triggered by radio RX interrupt)

#### Responsibilities

1. Wait for RX packet notification from radio ISR
2. Read packet from radio FIFO
3. Decode FSP frame
4. Decode NGHam FEC
5. Validate packet CRC
6. Parse command type
7. Execute command or queue for processing
8. Send acknowledgment

#### Command Types

| Command ID | Name | Description |
|------------|------|-------------|
| 0x01 | PING | Echo request |
| 0x02 | REQUEST_TELEMETRY | Request full telemetry |
| 0x10 | SET_TX_POWER | Set radio TX power |
| 0x11 | SET_FREQUENCY | Set radio frequency |
| 0x20 | DEPLOY_ANTENNA | Trigger antenna deployment |
| 0x30 | RESET_SYSTEM | Soft reset |
| 0x40 | ENTER_LOW_POWER | Enter low power mode |

#### Pseudocode

```c
void uplink_manager_task(void *pvParameters)
{
    uint8_t rx_buffer[256];
    uint8_t decoded_buffer[256];

    while (1)
    {
        /* Wait for RX notification from ISR */
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);

        /* Read packet from radio */
        uint16_t len = radio_recv(rx_buffer, sizeof(rx_buffer), 100);

        /* FSP decode */
        if (fsp_decode(rx_buffer, len, decoded_buffer) == 0)
        {
            /* NGHam decode with FEC */
            uint8_t payload[220];
            if (ngham_decode(decoded_buffer, payload) == 0)
            {
                /* Parse and execute command */
                process_command(payload);
            }
        }
    }
}
```

---

### 4. Downlink Manager Task

**File:** `/firmware/app/tasks/downlink_manager.c`

**Purpose:** Transmit telemetry and beacon packets to ground station.

**Priority:** 3 (High)

**Stack Size:** 512 words (2 KB)

**Execution:** Event-driven (command request or periodic beacon)

#### Responsibilities

1. Collect telemetry data from ttc_data_buf
2. Build FSAT packet
3. Encode with NGHam FEC
4. Frame with FSP
5. Transmit via radio
6. Log transmission statistics

#### Transmission Modes

**Beacon Mode:**
- Periodic transmission (every 30 seconds)
- Minimal telemetry (20 bytes)
- Lower power consumption

**Telemetry Mode:**
- On-demand (triggered by uplink command)
- Full telemetry packet (60 bytes)
- Includes all sensor data

#### Pseudocode

```c
void downlink_manager_task(void *pvParameters)
{
    TickType_t xLastBeaconTime = xTaskGetTickCount();
    const TickType_t xBeaconPeriod = pdMS_TO_TICKS(30000);  /* 30s */

    uint8_t packet_buffer[256];
    uint8_t encoded_buffer[256];

    while (1)
    {
        /* Check for telemetry request or beacon timeout */
        if (ulTaskNotifyTake(pdFALSE, pdMS_TO_TICKS(100)) > 0)
        {
            /* Build full telemetry packet */
            uint16_t len = build_telemetry_packet(packet_buffer);

            /* Encode and transmit */
            uint16_t encoded_len = ngham_encode(packet_buffer, len, encoded_buffer);
            fsp_frame(encoded_buffer, encoded_len);
            radio_send(encoded_buffer, encoded_len);
        }
        else if ((xTaskGetTickCount() - xLastBeaconTime) >= xBeaconPeriod)
        {
            /* Transmit beacon */
            uint16_t len = build_beacon_packet(packet_buffer);
            uint16_t encoded_len = ngham_encode(packet_buffer, len, encoded_buffer);
            radio_send(encoded_buffer, encoded_len);

            xLastBeaconTime = xTaskGetTickCount();
        }
    }
}
```

---

### 5. Read Sensors Task

**File:** `/firmware/app/tasks/read_sensors.c`

**Purpose:** Periodically read all sensors and update telemetry structure.

**Priority:** 2 (Medium)

**Stack Size:** 512 words (2 KB)

**Execution:** Periodic, every 10 seconds

#### Responsibilities

1. Read temperature sensors (I2C)
2. Read voltage/current monitors (I2C)
3. Read radio status (SPI)
4. Update ttc_data_buf structure
5. Check for out-of-range values
6. Generate alerts if necessary

#### Sensor List

| Sensor | Interface | Address | Data |
|--------|-----------|---------|------|
| TMP102 | I2C | 0x48 | MCU temperature |
| INA220 | I2C | 0x40 | Battery voltage |
| INA226 | I2C | 0x41 | Radio current |
| Si446x/SX127x | SPI | - | RSSI, temp |

#### Pseudocode

```c
void read_sensors_task(void *pvParameters)
{
    TickType_t xLastWakeTime = xTaskGetTickCount();
    const TickType_t xFrequency = pdMS_TO_TICKS(10000);  /* 10s */

    while (1)
    {
        vTaskDelayUntil(&xLastWakeTime, xFrequency);

        /* Read temperature sensors */
        int16_t temp_mcu;
        if (tmp102_read_temp(0x48, &temp_mcu) == 0)
        {
            ttc_data_buf.temperature_mcu = temp_mcu;
        }

        /* Read battery voltage */
        uint16_t voltage;
        if (ina220_read_voltage(0x40, &voltage) == 0)
        {
            ttc_data_buf.voltage_battery = voltage;
        }

        /* Read radio current */
        int16_t current;
        if (ina226_read_current(0x41, &current) == 0)
        {
            ttc_data_buf.current_radio = current;
        }

        /* Read radio status */
        ttc_data_buf.radio_rssi = radio_get_rssi();
        ttc_data_buf.radio_temperature = radio_get_temp();

        /* Check for alerts */
        check_sensor_limits();
    }
}
```

---

### 6. Time Control Task

**File:** `/firmware/app/tasks/time_control.c`

**Purpose:** Manage system time and synchronization.

**Priority:** 2 (Medium)

**Stack Size:** 256 words (1 KB)

**Execution:** Periodic, every 1 second

#### Responsibilities

1. Increment system time counter
2. Synchronize with OBDH time
3. Manage timekeeping during sleep modes

#### Pseudocode

```c
void time_control_task(void *pvParameters)
{
    TickType_t xLastWakeTime = xTaskGetTickCount();
    const TickType_t xFrequency = pdMS_TO_TICKS(1000);  /* 1s */

    while (1)
    {
        vTaskDelayUntil(&xLastWakeTime, xFrequency);

        /* Increment system time */
        system_increment_time();

        /* Check for time sync request */
        if (time_sync_pending)
        {
            system_set_time(obdh_time);
            time_sync_pending = false;
        }
    }
}
```

---

### 7. OBDH Server Task

**File:** `/firmware/app/tasks/obdh_server.c`

**Purpose:** Handle communication with On-Board Data Handling (OBDH) subsystem.

**Priority:** 3 (High)

**Stack Size:** 512 words (2 KB)

**Execution:** Event-driven (UART RX interrupt)

#### Responsibilities

1. Receive messages from OBDH via UART
2. Parse OBDH protocol packets
3. Process commands from OBDH
4. Send status updates to OBDH
5. Forward ground commands to OBDH

---

### 8. EPS Server Task

**File:** `/firmware/app/tasks/eps_server.c`

**Purpose:** Handle communication with Electrical Power System (EPS).

**Priority:** 3 (High)

**Stack Size:** 512 words (2 KB)

**Execution:** Event-driven (UART RX interrupt)

#### Responsibilities

1. Receive power status from EPS
2. Handle low-power warnings
3. Execute graceful shutdown on EPS request
4. Request power data periodically

---

### 9. Heartbeat Task

**File:** `/firmware/app/tasks/heartbeat.c`

**Purpose:** Visual indicator that firmware is running.

**Priority:** 1 (Low)

**Stack Size:** 256 words (1 KB)

**Execution:** Periodic, every 1 second

#### Responsibilities

1. Toggle heartbeat LED
2. Indicate system status via LED pattern

#### LED Patterns

| Pattern | Meaning |
|---------|---------|
| 1 Hz blink | Normal operation |
| 2 Hz blink | Warning state |
| Solid ON | Critical error |
| Solid OFF | System halted |

#### Pseudocode

```c
void heartbeat_task(void *pvParameters)
{
    TickType_t xLastWakeTime = xTaskGetTickCount();
    const TickType_t xFrequency = pdMS_TO_TICKS(1000);  /* 1s */

    while (1)
    {
        vTaskDelayUntil(&xLastWakeTime, xFrequency);

        /* Toggle LED */
        gpio_toggle(GPIO_PIN_LED);
    }
}
```

---

### 10. Antenna Deployment Task

**File:** `/firmware/app/tasks/antenna_deployment.c`

**Purpose:** Deploy satellite antennas after launch.

**Priority:** 4 (Critical)

**Stack Size:** 512 words (2 KB)

**Execution:** Event (triggered once after orbital insertion)

#### Responsibilities

1. Wait for deployment trigger
2. Execute deployment sequence
3. Monitor deployment status
4. Retry on failure (up to 3 attempts)
5. Report deployment status

---

### 11. System Reset Task

**File:** `/firmware/app/tasks/system_reset.c`

**Purpose:** Perform controlled system reset.

**Priority:** 4 (Critical)

**Stack Size:** 256 words (1 KB)

**Execution:** Event (triggered by command or critical error)

#### Responsibilities

1. Wait for reset trigger
2. Save critical data to flash
3. Notify OBDH of impending reset
4. Trigger system reset via NVIC

---

## Task Interactions

### Communication Diagram

```
┌─────────────┐      Notify       ┌─────────────┐
│  Radio ISR  │ ──────────────────→│   Uplink    │
└─────────────┘                    │   Manager   │
                                   └──────┬──────┘
                                          │ Queue
                                          ↓
                                   ┌─────────────┐
                                   │  Command    │
                                   │  Executor   │
                                   └──────┬──────┘
                                          │ Notify
                                          ↓
┌─────────────┐      Queue        ┌─────────────┐
│  Downlink   │ ←──────────────── │   Sensor    │
│   Manager   │                    │   Reader    │
└──────┬──────┘                    └─────────────┘
       │ SPI
       ↓
┌─────────────┐
│    Radio    │
│   Module    │
└─────────────┘
```

---

## Task Scheduling

### FreeRTOS Configuration

```c
/* FreeRTOSConfig.h */
#define configCPU_CLOCK_HZ              80000000    /* 80 MHz */
#define configTICK_RATE_HZ              1000        /* 1 ms tick */
#define configMAX_PRIORITIES            5
#define configMINIMAL_STACK_SIZE        128         /* 512 bytes */
#define configTOTAL_HEAP_SIZE           65536       /* 64 KB */
#define configUSE_PREEMPTION            1           /* Preemptive */
#define configUSE_IDLE_HOOK             0
#define configUSE_TICK_HOOK             0
#define configUSE_TIMERS                1
```

### Tick Interrupt

**Source:** SysTick Timer (ARM Cortex-M4 core peripheral)

**Frequency:** 1000 Hz (1 ms tick)

**Priority:** Lowest interrupt priority (configKERNEL_INTERRUPT_PRIORITY)

---

## Memory Usage

### Stack Allocation

| Task | Stack (words) | Stack (bytes) |
|------|---------------|---------------|
| startup | 512 | 2048 |
| watchdog_reset | 256 | 1024 |
| uplink_manager | 512 | 2048 |
| downlink_manager | 512 | 2048 |
| obdh_server | 512 | 2048 |
| eps_server | 512 | 2048 |
| antenna_deployment | 512 | 2048 |
| time_control | 256 | 1024 |
| read_sensors | 512 | 2048 |
| radio_reset | 256 | 1024 |
| heartbeat | 256 | 1024 |
| system_reset | 256 | 1024 |
| IDLE | 128 | 512 |
| **Total** | **4992** | **~20 KB** |

### Heap Usage

- FreeRTOS Heap: 64 KB (configTOTAL_HEAP_SIZE)
- Queues: ~2 KB
- Timers: ~1 KB
- Free space: ~61 KB

---

## Debugging Tasks

### Runtime Stats

Enable FreeRTOS runtime statistics:

```c
#define configGENERATE_RUN_TIME_STATS   1
#define configUSE_TRACE_FACILITY        1
#define configUSE_STATS_FORMATTING_FUNCTIONS 1
```

### Task List Command

```c
void print_task_list(void)
{
    char buffer[512];
    vTaskList(buffer);
    printf("%s\r\n", buffer);
}
```

**Output:**
```
Task            State   Prio    Stack   Num
---------------------------------------------
uplink_manager  R       3       200     2
downlink_mgr    B       3       180     3
read_sensors    B       2       150     4
heartbeat       B       1       220     5
IDLE            R       0       100     1
```

---

## Revision History

| Version | Date | Author | Description |
|---------|------|--------|-------------|
| 1.0 | 2024-11-18 | Port Team | Initial tasks documentation for STM32 port |
