# TTC 2.0 Firmware Tasks Documentation

## Document Information

- **Version**: 2.0 (STM32L476RG Port)
- **Date**: 2025
- **Author**: TTC 2.0 Development Team

---

## Table of Contents

1. [Overview](#overview)
2. [Task List](#task-list)
3. [Task Details](#task-details)
4. [Task Synchronization](#task-synchronization)
5. [Task Timing Analysis](#task-timing-analysis)

---

## 1. Overview

### 1.1 Real-Time Operating System

TTC 2.0 firmware uses **FreeRTOS v10.2.1+** with the following configuration:

| Parameter | Value | Description |
|-----------|-------|-------------|
| Scheduler | Preemptive | Higher priority tasks preempt lower |
| Tick Rate | 1000 Hz (1 ms) | System time resolution |
| Max Priorities | 6 | Priority 0 (idle) to 5 (highest) |
| Total Heap | 40 KB | Dynamic memory for tasks/queues |
| Stack Overflow | Level 2 | Check during context switch |

### 1.2 Task Priority Assignment

```
Priority 5 (Highest) ┐
                     ├─ Startup Task (one-shot)
                     └─ Antenna Deployment Task

Priority 4           ┐
                     └─ Radio Reset Task

Priority 3           ┐
                     ├─ OBDH Server Task
                     ├─ EPS Server Task
                     ├─ Uplink Manager Task
                     ├─ Downlink Manager Task
                     ├─ Time Control Task
                     └─ Read Sensors Task

Priority 2           ┐
                     ├─ System Reset Task
                     └─ Read Antenna Task

Priority 1           ┐
                     ├─ Heartbeat Task
                     └─ Watchdog Reset Task

Priority 0 (Idle)    ┐
                     └─ Idle Task (FreeRTOS)
```

---

## 2. Task List

### 2.1 Summary Table

| Task Name | Priority | Stack (bytes) | Period | Purpose |
|-----------|----------|---------------|--------|---------|
| Startup | 5 | 500 | One-shot | System initialization |
| Antenna Deployment | 5 | 150 | Event | Deploy antennas after launch |
| Radio Reset | 4 | 128 | Event | Radio watchdog/recovery |
| OBDH Server | 3 | 2000 | Event | Communication with OBDH |
| EPS Server | 3 | 1000 | Event | Communication with EPS |
| Uplink Manager | 3 | 2000 | Event | Process uplink commands |
| Downlink Manager | 3 | 2000 | Event | Transmit downlink packets |
| Time Control | 3 | 128 | 1 second | System time management |
| Read Sensors | 3 | 128 | 30 seconds | Periodic sensor reading |
| System Reset | 2 | 128 | Event | Handle system reset |
| Read Antenna | 2 | 150 | 60 seconds | Antenna status monitoring |
| Heartbeat | 1 | 160 | 1 second | LED heartbeat indicator |
| Watchdog Reset | 1 | 150 | 500 ms | Kick watchdog timer |

**Total Stack Usage**: ~6.5 KB (out of 40 KB heap + remainder in SRAM)

---

## 3. Task Details

### 3.1 Startup Task

**Priority**: 5 (Highest)
**Stack**: 500 bytes
**Type**: One-shot (suspends after completion)

**Purpose**: Initialize all system components in sequence

**Sequence**:
```c
void task_startup(void *pvParameters)
{
    /* 1. Initialize logging */
    sys_log_init();
    sys_log_print_msg("TTC 2.0 v");
    sys_log_print_msg(FIRMWARE_VERSION);
    sys_log_new_line();

    /* 2. Initialize internal flash */
    flash_init();

    /* 3. Initialize LEDs */
    leds_init();
    leds_set(LED_SYSTEM, true);

    /* 4. Initialize power monitor */
    power_monitor_init();

    /* 5. Initialize temperature sensor */
    temp_sensor_init();

    /* 6. Initialize radio */
    radio_init();

    /* 7. Initialize NGHam protocol */
    ngham_init();

    /* 8. Initialize antenna interface */
    antenna_init();

    /* 9. Initialize OBDH interface */
    obdh_init();

    /* 10. Initialize EPS interface */
    eps_init();

    /* 11. Load/update reset counter */
    uint16_t reset_count = flash_read_reset_count();
    reset_count++;
    flash_write_reset_count(reset_count);

    sys_log_print_msg("Reset count: ");
    sys_log_print_uint(reset_count);
    sys_log_new_line();

    /* 12. Signal startup complete */
    xEventGroupSetBits(startup_event_group, STARTUP_DONE_BIT);

    /* 13. Suspend this task (no longer needed) */
    vTaskSuspend(NULL);
}
```

**Timing**: ~500-1000 ms for complete initialization

---

### 3.2 Antenna Deployment Task

**Priority**: 5
**Stack**: 150 bytes
**Type**: Event-driven (triggered after 30-minute delay)

**Purpose**: Automatically deploy antennas 30 minutes after first boot

**Logic**:
```c
void task_antenna_deployment(void *pvParameters)
{
    /* Wait for startup to complete */
    xEventGroupWaitBits(startup_event_group, STARTUP_DONE_BIT,
                        pdFALSE, pdTRUE, portMAX_DELAY);

    /* Check if antennas already deployed */
    if (flash_read_antenna_deployed()) {
        sys_log_print_msg("Antennas already deployed\n");
        vTaskSuspend(NULL);
        return;
    }

    /* Wait 30 minutes after boot */
    vTaskDelay(pdMS_TO_TICKS(30 * 60 * 1000));

    /* Deploy each antenna with retries */
    for (uint8_t ant = 1; ant <= 4; ant++) {
        for (uint8_t retry = 0; retry < 3; retry++) {
            if (antenna_deploy(ant, 5) == 0) {
                break;  /* Success */
            }
            vTaskDelay(pdMS_TO_TICKS(10000));  /* 10s between retries */
        }
    }

    /* Mark as deployed in flash */
    flash_write_antenna_deployed(true);

    /* Suspend task */
    vTaskSuspend(NULL);
}
```

**Timing**: 30 minutes + deployment time (~1 minute)

---

### 3.3 Radio Reset Task

**Priority**: 4
**Stack**: 128 bytes
**Type**: Event-driven (triggered on radio timeout)

**Purpose**: Monitor radio health and reset if unresponsive

**Logic**:
```c
void task_radio_reset(void *pvParameters)
{
    while (1) {
        /* Wait for radio timeout event */
        xEventGroupWaitBits(radio_event_group, RADIO_TIMEOUT_BIT,
                           pdTRUE, pdFALSE, portMAX_DELAY);

        sys_log_print_msg("Radio timeout detected, resetting...\n");

        /* Reset radio */
        radio_reset();
        vTaskDelay(pdMS_TO_TICKS(100));

        /* Reinitialize */
        if (radio_init() == 0) {
            sys_log_print_msg("Radio reset successful\n");
        } else {
            sys_log_print_msg("Radio reset failed\n");
        }
    }
}
```

**Timing**: Responds within 100 ms of timeout event

---

### 3.4 OBDH Server Task

**Priority**: 3
**Stack**: 2000 bytes
**Type**: Event-driven (UART interrupt)

**Purpose**: Handle communication with on-board computer

**Logic**:
```c
void task_obdh_server(void *pvParameters)
{
    obdh_packet_t packet;

    while (1) {
        /* Wait for UART data */
        if (obdh_receive_packet(&packet, 1000) == 0) {
            switch (packet.command) {
                case CMD_REQUEST_TIME:
                    obdh_send_time();
                    break;

                case CMD_SET_TIME:
                    obdh_set_time(&packet);
                    break;

                case CMD_REQUEST_TELEMETRY:
                    obdh_send_telemetry();
                    break;

                case CMD_FORWARD_TO_GROUND:
                    downlink_queue_packet(&packet);
                    break;

                default:
                    sys_log_print_msg("Unknown OBDH command\n");
                    break;
            }
        }
    }
}
```

**Timing**: Responds within 10 ms of receiving packet

---

### 3.5 EPS Server Task

**Priority**: 3
**Stack**: 1000 bytes
**Type**: Periodic (1 second) and event-driven

**Purpose**: Monitor power system and respond to EPS requests

**Logic**:
```c
void task_eps_server(void *pvParameters)
{
    TickType_t xLastWakeTime = xTaskGetTickCount();

    while (1) {
        /* Read EPS data */
        eps_data_t data;
        if (eps_read_data(&data) == 0) {
            /* Check for low battery */
            if (data.battery_soc < 20) {
                sys_log_print_msg("WARNING: Low battery\n");
                /* Enter low-power mode */
                radio_set_power(10);  /* Reduce TX power */
            }

            /* Store in telemetry buffer */
            telemetry_store_eps_data(&data);
        }

        /* Wait for next period */
        vTaskDelayUntil(&xLastWakeTime, pdMS_TO_TICKS(1000));
    }
}
```

**Timing**: Runs every 1 second

---

### 3.6 Uplink Manager Task

**Priority**: 3
**Stack**: 2000 bytes
**Type**: Event-driven (radio interrupt)

**Purpose**: Process received commands from ground station

**Logic**:
```c
void task_uplink_manager(void *pvParameters)
{
    radio_packet_t rx_packet;

    while (1) {
        /* Wait for radio RX interrupt */
        xSemaphoreTake(radio_rx_sem, portMAX_DELAY);

        /* Read packet from radio */
        if (radio_rx_packet(&rx_packet) == 0) {
            /* Decode NGHam */
            uint8_t decoded[256];
            uint16_t decoded_len;

            if (ngham_decode(&rx_packet, decoded, &decoded_len) == 0) {
                /* Parse command */
                command_t cmd;
                if (parse_command(decoded, decoded_len, &cmd) == 0) {
                    /* Execute command */
                    execute_command(&cmd);

                    /* Send ACK */
                    send_ack(cmd.id);
                } else {
                    /* Send NACK */
                    send_nack(cmd.id, ERROR_INVALID_COMMAND);
                }
            } else {
                sys_log_print_msg("NGHam decode error\n");
            }
        }
    }
}
```

**Timing**: Processes command within 20 ms of radio interrupt

---

### 3.7 Downlink Manager Task

**Priority**: 3
**Stack**: 2000 bytes
**Type**: Event-driven (queue)

**Purpose**: Transmit telemetry and responses to ground station

**Logic**:
```c
void task_downlink_manager(void *pvParameters)
{
    telemetry_packet_t packet;

    while (1) {
        /* Wait for packet in queue */
        xQueueReceive(downlink_queue, &packet, portMAX_DELAY);

        /* Encode with NGHam */
        uint8_t encoded[256];
        uint16_t encoded_len;

        ngham_encode(&packet, sizeof(packet), encoded, &encoded_len);

        /* Transmit via radio */
        if (radio_tx_packet(encoded, encoded_len) == 0) {
            /* Wait for TX complete */
            xSemaphoreTake(radio_tx_sem, pdMS_TO_TICKS(500));

            sys_log_print_msg("Downlink sent\n");
        } else {
            sys_log_print_msg("Downlink failed\n");
        }
    }
}
```

**Timing**: Transmits packet within 100 ms of queuing

---

### 3.8 Time Control Task

**Priority**: 3
**Stack**: 128 bytes
**Type**: Periodic (1 second)

**Purpose**: Maintain system time and sync with OBDH

**Logic**:
```c
void task_time_control(void *pvParameters)
{
    TickType_t xLastWakeTime = xTaskGetTickCount();
    static uint32_t system_time_sec = 0;

    while (1) {
        /* Increment time */
        system_time_sec++;

        /* Sync with OBDH every hour */
        if (system_time_sec % 3600 == 0) {
            obdh_request_time_sync();
        }

        vTaskDelayUntil(&xLastWakeTime, pdMS_TO_TICKS(1000));
    }
}
```

**Timing**: Runs every 1 second

---

### 3.9 Read Sensors Task

**Priority**: 3
**Stack**: 128 bytes
**Type**: Periodic (30 seconds)

**Purpose**: Read temperature and power sensors periodically

**Logic**:
```c
void task_read_sensors(void *pvParameters)
{
    TickType_t xLastWakeTime = xTaskGetTickCount();

    while (1) {
        /* Read temperature */
        int16_t temp = temp_sensor_read();

        /* Read power monitor */
        uint16_t voltage, current;
        power_monitor_read(&voltage, &current);

        /* Store telemetry */
        telemetry_store_sensors(temp, voltage, current);

        /* Queue for downlink if significant change */
        if (abs(temp - last_temp) > 5) {
            downlink_queue_sensor_data(temp, voltage, current);
        }

        vTaskDelayUntil(&xLastWakeTime, pdMS_TO_TICKS(30000));
    }
}
```

**Timing**: Runs every 30 seconds

---

### 3.10 System Reset Task

**Priority**: 2
**Stack**: 128 bytes
**Type**: Event-driven

**Purpose**: Handle graceful system reset

**Logic**:
```c
void task_system_reset(void *pvParameters)
{
    while (1) {
        /* Wait for reset event */
        xEventGroupWaitBits(system_event_group, RESET_REQUEST_BIT,
                           pdTRUE, pdFALSE, portMAX_DELAY);

        sys_log_print_msg("System reset requested\n");

        /* Save state to flash */
        flash_write_reset_count(reset_count + 1);

        /* Delay for log output */
        vTaskDelay(pdMS_TO_TICKS(100));

        /* Perform reset */
        NVIC_SystemReset();
    }
}
```

**Timing**: Resets system within 200 ms of request

---

### 3.11 Read Antenna Task

**Priority**: 2
**Stack**: 150 bytes
**Type**: Periodic (60 seconds)

**Purpose**: Monitor antenna deployment status

**Logic**:
```c
void task_read_antenna(void *pvParameters)
{
    TickType_t xLastWakeTime = xTaskGetTickCount();

    while (1) {
        /* Read antenna status */
        uint8_t status = antenna_read_status();

        /* Store in telemetry */
        telemetry_store_antenna_status(status);

        vTaskDelayUntil(&xLastWakeTime, pdMS_TO_TICKS(60000));
    }
}
```

**Timing**: Runs every 60 seconds

---

### 3.12 Heartbeat Task

**Priority**: 1
**Stack**: 160 bytes
**Type**: Periodic (1 second)

**Purpose**: Toggle LED to indicate system is alive

**Logic**:
```c
void task_heartbeat(void *pvParameters)
{
    TickType_t xLastWakeTime = xTaskGetTickCount();

    while (1) {
        /* Toggle system LED */
        leds_toggle(LED_SYSTEM);

        vTaskDelayUntil(&xLastWakeTime, pdMS_TO_TICKS(1000));
    }
}
```

**Timing**: Runs every 1 second

---

### 3.13 Watchdog Reset Task

**Priority**: 1 (Lowest)
**Stack**: 150 bytes
**Type**: Periodic (500 ms)

**Purpose**: Kick watchdog timer to prevent system reset

**Logic**:
```c
void task_watchdog_reset(void *pvParameters)
{
    TickType_t xLastWakeTime = xTaskGetTickCount();

    while (1) {
        /* Kick internal watchdog */
        wdt_reset_internal();

        /* Kick external watchdog */
        wdt_reset_external();

        vTaskDelayUntil(&xLastWakeTime, pdMS_TO_TICKS(500));
    }
}
```

**Timing**: Runs every 500 ms

---

## 4. Task Synchronization

### 4.1 Semaphores

| Semaphore | Type | Purpose |
|-----------|------|---------|
| radio_rx_sem | Binary | Radio RX interrupt notification |
| radio_tx_sem | Binary | Radio TX complete notification |
| radio_mutex | Mutex | Protect radio SPI access |
| i2c_mutex | Mutex | Protect I2C bus access |

### 4.2 Queues

| Queue | Size | Item Size | Purpose |
|-------|------|-----------|---------|
| downlink_queue | 10 | 256 bytes | Downlink packet buffer |
| obdh_rx_queue | 5 | 256 bytes | OBDH received data |

### 4.3 Event Groups

| Event Group | Bits | Purpose |
|-------------|------|---------|
| startup_event_group | STARTUP_DONE_BIT | Signal startup complete |
| radio_event_group | RADIO_TIMEOUT_BIT | Radio health monitoring |
| system_event_group | RESET_REQUEST_BIT | System reset request |

---

## 5. Task Timing Analysis

### 5.1 CPU Utilization

Assuming 80 MHz STM32L476RG:

| Task | Period | Exec Time | CPU % |
|------|--------|-----------|-------|
| Watchdog Reset | 500 ms | 0.1 ms | 0.02% |
| Heartbeat | 1 s | 0.05 ms | 0.005% |
| Time Control | 1 s | 0.1 ms | 0.01% |
| EPS Server | 1 s | 2 ms | 0.2% |
| Read Sensors | 30 s | 5 ms | 0.017% |
| Read Antenna | 60 s | 3 ms | 0.005% |
| OBDH Server | Event | 1 ms | ~0.1% |
| Uplink Manager | Event | 20 ms | ~0.5% |
| Downlink Manager | Event | 50 ms | ~1% |
| **Total** | - | - | **~2%** |

**Idle Time**: ~98% (available for low-power modes)

### 5.2 Worst-Case Response Time

| Event | Response Time |
|-------|---------------|
| Radio RX interrupt | < 1 ms |
| Uplink command processing | < 30 ms |
| Downlink transmission | < 100 ms |
| OBDH request | < 20 ms |
| Watchdog kick | < 500 ms |

---

**End of Document**
