# TTC 2.0 Firmware Task Architecture

## Overview

The TTC 2.0 firmware uses FreeRTOS as its real-time operating system, implementing a task-based architecture for concurrent execution of multiple subsystem functions. This document describes the task structure, scheduling, synchronization, and overall firmware architecture.

---

## FreeRTOS Configuration

Location: `firmware/config/FreeRTOSConfig.h`

### Key Parameters

| Parameter | Value | Description |
|-----------|-------|-------------|
| **CPU Clock** | 32 MHz | MSP430 main clock frequency |
| **Tick Rate** | 1000 Hz | System tick every 1 millisecond |
| **Max Priorities** | 5 | Priority levels 0-4 (0 = lowest, 4 = highest) |
| **Scheduler Type** | Preemptive | Higher priority tasks preempt lower priority |
| **Min Stack Size** | 128 bytes | Minimum task stack (typically use more) |
| **Total Heap** | ~8 KB | Total memory for dynamic allocation |

### Scheduler Behavior

**Preemptive Priority Scheduling**:
- Higher priority tasks run immediately when ready
- Equal priority tasks use round-robin time slicing
- Tick period: 1 ms

**Example**:
```
Priority 5 task (OBDH Server) preempts all others
Priority 3 tasks (Uplink/Downlink) share CPU time
Priority 1 tasks wait for idle time
```

---

## Task Overview

Location: `firmware/app/tasks/`

### Task Summary Table

| Task Name | Priority | Period (ms) | Stack (bytes) | File | Purpose |
|-----------|----------|-------------|---------------|------|---------|
| **Startup** | N/A | One-shot | Variable | `startup.c` | Initialize all subsystems |
| **OBDH Server** | 5 (Highest) | 100 | 2000 | `obdh.c` | Handle OBDH communication |
| **Uplink Manager** | 3 | 300 | 2000 | `uplink.c` | Receive RF packets |
| **Downlink Manager** | 3 | 150 | 2000 | `downlink.c` | Transmit RF packets |
| **Time Control** | Variable | Variable | Variable | `time_control.c` | System time management |
| **Read Sensors** | Variable | Variable | Variable | `read_sensors.c` | Telemetry collection |
| **Heartbeat** | Variable | Variable | Variable | `heartbeat.c` | Status LED blinking |
| **Watchdog Reset** | Variable | Variable | Variable | `watchdog.c` | Feed hardware watchdog |
| **System Reset** | Variable | Variable | Variable | `system_reset.c` | Scheduled resets |
| **Radio Reset** | Variable | Variable | Variable | `radio_reset.c` | Radio recovery |
| **Antenna Deployment** | Variable | Variable | Variable | `antenna_deploy.c` | Deploy antenna on orbit |
| **Read Antenna** | Variable | Variable | Variable | `read_antenna.c` | Antenna telemetry |
| **EPS Server** | Variable | Variable | Variable | `eps.c` | EPS communication (module 1) |

---

## Task Details

### Startup Task

**File**: `firmware/app/tasks/startup.c`

**Priority**: N/A (suspends after completion)

**Purpose**: Initialize all hardware and software subsystems before other tasks begin

**Execution Flow**:
```
1. Initialize system logger (UART)
2. Initialize internal flash memory
3. Initialize LED drivers
4. Initialize power sensor (INA22x)
5. Initialize temperature sensor
6. Initialize radio (Si446x/SX127x)
7. Initialize NGHam protocol library
8. Initialize antenna interface
9. Initialize EPS/OBDH interfaces
10. Set startup completion event flag
11. Suspend task (never runs again)
```

**Synchronization**:
```c
// Startup task sets this bit when done
xEventGroupSetBits(task_startup_status, TASK_STARTUP_DONE);

// All other tasks wait for this bit
xEventGroupWaitBits(task_startup_status, TASK_STARTUP_DONE,
                    pdFALSE, pdTRUE, portMAX_DELAY);
```

**Code Structure**:
```c
void task_startup(void *pvParameters) {
    // Initialize all subsystems
    sys_log_init();
    media_init();
    leds_init();
    power_sensor_init();
    temp_sensor_init();
    radio_init();
    ngham_init();
    antenna_init();
    obdh_init();

    // Signal completion
    xEventGroupSetBits(task_startup_status, TASK_STARTUP_DONE);

    // Suspend forever
    vTaskSuspend(NULL);
}
```

**Error Handling**: If any initialization fails, system may reset or enter safe mode

---

### OBDH Server Task

**File**: `firmware/app/tasks/obdh.c`

**Priority**: 5 (Highest)

**Period**: 100 ms

**Stack**: 2000 bytes

**Purpose**: Handle all communication with the satellite's OBDH computer via SPI slave

**Execution Flow**:
```c
void task_obdh_server(void *pvParameters) {
    // Wait for startup
    xEventGroupWaitBits(task_startup_status, TASK_STARTUP_DONE, ...);

    while(1) {
        if (spi_slave_read_available()) {
            // Read command from OBDH
            obdh_read_request(cmd_buffer);

            // Parse command
            uint8_t cmd = cmd_buffer[1];
            uint8_t param = cmd_buffer[2];

            // Process command
            switch(cmd) {
                case CMD_READ_PARAM:
                    obdh_send_parameter(param);
                    break;
                case CMD_WRITE_PARAM:
                    obdh_write_parameter(param, value);
                    break;
                case CMD_TRANSMIT_PACKET:
                    downlink_add_packet(packet, size);
                    break;
                case CMD_READ_PACKET:
                    uplink_pop_packet(packet, &size);
                    obdh_send_response(packet, size);
                    break;
            }
        }

        vTaskDelay(pdMS_TO_TICKS(100));  // 100 ms period
    }
}
```

**Supported Commands** (CMDPR Protocol):
- `0x01` READ_PARAM: Request telemetry parameter
- `0x02` WRITE_PARAM: Write configuration
- `0x03` TRANSMIT_PACKET: Queue packet for downlink
- `0x04` READ_FIRST_PACKET: Get received uplink packet

**Critical Sections**:
```c
taskENTER_CRITICAL();
// Access shared data structures
uplink_pop_packet(packet, &size);
taskEXIT_CRITICAL();
```

**Rationale for High Priority**: OBDH communication is time-critical to maintain satellite command/control link

---

### Uplink Manager Task

**File**: `firmware/app/tasks/uplink.c`

**Priority**: 3

**Period**: 300 ms

**Stack**: 2000 bytes

**Purpose**: Receive packets from ground station via radio

**Execution Flow**:
```c
void task_uplink_manager(void *pvParameters) {
    // Wait for startup
    xEventGroupWaitBits(task_startup_status, TASK_STARTUP_DONE, ...);

    uint8_t rx_buffer[256];
    uint8_t decoded_packet[230];
    uint16_t decoded_size;

    while(1) {
        // Check if radio has data
        if (radio_available()) {
            // Receive raw packet
            int rx_len = radio_recv(rx_buffer, 256, 1000);  // 1 sec timeout

            if (rx_len > 0) {
                // Decode NGHam packet
                if (ngham_decode(rx_buffer, rx_len, decoded_packet, &decoded_size) == 0) {
                    // Add to uplink buffer
                    uplink_add_packet(decoded_packet, decoded_size);

                    // Log reception
                    sys_log_print("Uplink packet received\n");

                    // Update telemetry
                    ttc_data_buf.radio.last_uplink_count++;
                } else {
                    // Decoding failed (corrupted packet)
                    ttc_data_buf.radio.error_count++;
                }
            }
        }

        vTaskDelay(pdMS_TO_TICKS(300));  // 300 ms period
    }
}
```

**Radio Polling**: Uses `radio_available()` to check NIRQ pin before reading

**NGHam Decoding**: Applies error correction to received data

**Buffer Management**: Adds packets to circular FIFO (`up_buf`)

---

### Downlink Manager Task

**File**: `firmware/app/tasks/downlink.c`

**Priority**: 3

**Period**: 150 ms

**Stack**: 2000 bytes

**Purpose**: Transmit packets to ground station via radio

**Execution Flow**:
```c
void task_downlink_manager(void *pvParameters) {
    // Wait for startup
    xEventGroupWaitBits(task_startup_status, TASK_STARTUP_DONE, ...);

    uint8_t packet[230];
    uint8_t encoded_packet[300];
    uint16_t packet_size;
    uint16_t encoded_size;

    while(1) {
        // Check if downlink buffer has packets
        if (downlink_pop_packet(packet, &packet_size) == 0) {
            // Encode with NGHam
            ngham_encode(packet, packet_size, encoded_packet);
            encoded_size = ngham_get_encoded_size(packet_size);

            // Transmit (skip first 8 bytes - preamble/sync)
            radio_send(&encoded_packet[8], encoded_size - 8);

            // Update telemetry
            ttc_data_buf.radio.last_downlink_count++;

            sys_log_print("Downlink packet sent\n");
        }

        vTaskDelay(pdMS_TO_TICKS(150));  // 150 ms period
    }
}
```

**NGHam Encoding**: Adds error correction before transmission

**Radio Mutex**: `radio_send()` uses mutex to prevent conflicts with uplink task

**Buffer Management**: Pops packets from circular FIFO (`down_buf`)

---

### Time Control Task

**File**: `firmware/app/tasks/time_control.c`

**Purpose**: Maintain system timestamp and manage time-based events

**Execution Flow**:
```c
void task_time_control(void *pvParameters) {
    xEventGroupWaitBits(task_startup_status, TASK_STARTUP_DONE, ...);

    while(1) {
        // Update timestamp (FreeRTOS ticks)
        ttc_data_buf.timestamp = xTaskGetTickCount();

        vTaskDelay(pdMS_TO_TICKS(1000));  // Update every second
    }
}
```

**Timestamp Units**: Milliseconds since boot (FreeRTOS tick count)

---

### Read Sensors Task

**File**: `firmware/app/tasks/read_sensors.c`

**Purpose**: Periodically collect telemetry from sensors

**Execution Flow**:
```c
void task_read_sensors(void *pvParameters) {
    xEventGroupWaitBits(task_startup_status, TASK_STARTUP_DONE, ...);

    while(1) {
        // Read power sensor
        ttc_data_buf.voltage = power_sensor_read_voltage();
        ttc_data_buf.current = power_sensor_read_current();
        ttc_data_buf.power = power_sensor_read_power();

        // Read temperature
        ttc_data_buf.temperature = temp_sensor_read();

        // Read radio telemetry
        ttc_data_buf.radio.temperature = radio_get_temperature();
        ttc_data_buf.radio.rssi = radio_get_rssi();

        vTaskDelay(pdMS_TO_TICKS(5000));  // Every 5 seconds
    }
}
```

**Sensor List**:
- INA22x power sensor (voltage, current, power)
- Internal ADC temperature
- Radio IC temperature
- Radio RSSI (signal strength)

---

### Heartbeat Task

**File**: `firmware/app/tasks/heartbeat.c`

**Purpose**: Blink status LED to indicate system is alive

**Execution Flow**:
```c
void task_heartbeat(void *pvParameters) {
    xEventGroupWaitBits(task_startup_status, TASK_STARTUP_DONE, ...);

    while(1) {
        leds_toggle(LED_HEARTBEAT);
        vTaskDelay(pdMS_TO_TICKS(1000));  // Blink every 1 second
    }
}
```

---

### Watchdog Reset Task

**File**: `firmware/app/tasks/watchdog.c`

**Purpose**: Periodically feed hardware watchdog to prevent system reset

**Execution Flow**:
```c
void task_watchdog_reset(void *pvParameters) {
    xEventGroupWaitBits(task_startup_status, TASK_STARTUP_DONE, ...);

    while(1) {
        watchdog_reset();  // Feed the watchdog
        vTaskDelay(pdMS_TO_TICKS(500));  // Every 500 ms
    }
}
```

**Watchdog Timeout**: Typically 1-2 seconds (configured in hardware)

**Safety**: If this task stops running, system resets automatically

---

### System Reset Task

**File**: `firmware/app/tasks/system_reset.c`

**Purpose**: Perform scheduled system resets for maintenance

**Execution Flow**:
```c
void task_system_reset(void *pvParameters) {
    xEventGroupWaitBits(task_startup_status, TASK_STARTUP_DONE, ...);

    while(1) {
        // Wait for reset interval (e.g., 24 hours)
        vTaskDelay(pdMS_TO_TICKS(24 * 60 * 60 * 1000));

        // Increment reset counter
        ttc_data_buf.reset_counter++;

        // Trigger system reset
        system_reset();
    }
}
```

**Purpose**: Prevent long-term memory leaks or stuck states

---

### Radio Reset Task

**File**: `firmware/app/tasks/radio_reset.c`

**Purpose**: Monitor radio health and perform recovery if needed

**Execution Flow**:
```c
void task_radio_reset(void *pvParameters) {
    xEventGroupWaitBits(task_startup_status, TASK_STARTUP_DONE, ...);

    uint32_t last_rx_count = 0;

    while(1) {
        // Check if radio is stuck (no RX for extended period)
        if (radio_check_health() == false) {
            sys_log_print("Radio health check failed - resetting\n");

            radio_reset();
            radio_init();
        }

        vTaskDelay(pdMS_TO_TICKS(60000));  // Check every minute
    }
}
```

**Recovery Actions**:
- Hardware reset (toggle SDN pin)
- Re-initialize radio
- Restore configuration

---

### Antenna Deployment Task

**File**: `firmware/app/tasks/antenna_deploy.c`

**Purpose**: Deploy antenna after satellite deployment from rocket

**Execution Flow**:
```c
void task_antenna_deploy(void *pvParameters) {
    xEventGroupWaitBits(task_startup_status, TASK_STARTUP_DONE, ...);

    // Wait for deployment delay (e.g., 45 minutes after boot)
    vTaskDelay(pdMS_TO_TICKS(45 * 60 * 1000));

    // Check if already deployed
    if (!antenna_is_deployed()) {
        sys_log_print("Starting antenna deployment\n");

        // Attempt deployment sequence
        for (int i = 0; i < 4; i++) {
            antenna_deploy(i);  // Deploy antenna i
            vTaskDelay(pdMS_TO_TICKS(5000));  // Wait 5 seconds
        }
    }

    // Task suspends after deployment
    vTaskSuspend(NULL);
}
```

**Deployment Sequence**: Typically deploys 4 antenna elements sequentially

**One-Shot Task**: Runs once then suspends permanently

---

### Antenna Telemetry Task

**File**: `firmware/app/tasks/read_antenna.c`

**Purpose**: Read antenna status and telemetry

**Execution Flow**:
```c
void task_read_antenna(void *pvParameters) {
    xEventGroupWaitBits(task_startup_status, TASK_STARTUP_DONE, ...);

    while(1) {
        // Read antenna telemetry
        antenna_read_telemetry(&ttc_data_buf.antenna);

        vTaskDelay(pdMS_TO_TICKS(10000));  // Every 10 seconds
    }
}
```

---

### EPS Server Task

**File**: `firmware/app/tasks/eps.c`

**Purpose**: Communicate with EPS (Electrical Power System) on module 1 variant

**Execution Flow**: Similar to OBDH server but uses different interface

**Note**: Only compiled/enabled for TTC module 1

---

## Task Synchronization

### Event Groups

**Purpose**: Signal task startup completion

```c
EventGroupHandle_t task_startup_status;

// In main()
task_startup_status = xEventGroupCreate();

// In startup task
xEventGroupSetBits(task_startup_status, TASK_STARTUP_DONE);

// In all other tasks
xEventGroupWaitBits(task_startup_status, TASK_STARTUP_DONE,
                    pdFALSE, pdTRUE, portMAX_DELAY);
```

**Flags**:
- `TASK_STARTUP_DONE` (bit 0): Set when startup completes

---

### Mutexes

**Purpose**: Protect radio hardware from concurrent access

```c
SemaphoreHandle_t radio_mutex;

// In radio driver initialization
radio_mutex = xSemaphoreCreateMutex();

// In radio_send()
xSemaphoreTake(radio_mutex, portMAX_DELAY);
// ... transmit packet ...
xSemaphoreGive(radio_mutex);
```

**Protected Resources**:
- Radio SPI transactions
- Radio state changes (TX/RX mode)

---

### Critical Sections

**Purpose**: Atomic access to shared data structures

```c
taskENTER_CRITICAL();
// Access ttc_data_buf
uplink_pop_packet(packet, &size);
taskEXIT_CRITICAL();
```

**When to Use**:
- Short, time-critical operations
- Reading/writing shared variables
- Modifying linked lists or queues

**Warning**: Keep critical sections as short as possible (<100 µs)

---

### Task Delays

**Purpose**: Periodic task execution

```c
vTaskDelay(pdMS_TO_TICKS(100));  // Delay 100 milliseconds
```

**Behavior**:
- Task enters BLOCKED state
- Does not consume CPU time
- Resumes after delay expires

---

## Task Scheduling Examples

### Timeline Example (10ms window)

```
Time (ms) | Priority 5 | Priority 3 | Priority 1
----------|------------|------------|------------
0         | OBDH       |            |
1         | OBDH       |            |
2         | OBDH       |            |
3         |            | Uplink     |
4         |            | Uplink     |
5         |            | Downlink   |
6         |            | Downlink   |
7         |            |            | Heartbeat
8         | OBDH       |            |
9         | OBDH       |            |
```

**Note**: Higher priority tasks preempt lower priority tasks immediately

---

### CPU Utilization Estimate

Approximate CPU time per task (per period):

| Task | Period (ms) | Execution (ms) | CPU % |
|------|-------------|----------------|-------|
| OBDH Server | 100 | 5 | 5% |
| Uplink | 300 | 10 | 3.3% |
| Downlink | 150 | 15 | 10% |
| Sensors | 5000 | 5 | 0.1% |
| Heartbeat | 1000 | 0.5 | 0.05% |
| Watchdog | 500 | 0.1 | 0.02% |
| **Total** | | | **~18.5%** |

**Idle Time**: ~81.5% available for lower priority tasks and sleep

---

## Firmware Architecture Layers

### Layer Diagram

```
┌───────────────────────────────────────────────┐
│         Application Layer                     │
│  - FreeRTOS Tasks                            │
│  - Application Logic                         │
│  - NGHam Protocol                            │
│  - Data Structures (ttc_data)                │
└───────────────┬───────────────────────────────┘
                │
┌───────────────▼───────────────────────────────┐
│         Device Abstraction Layer              │
│  - Radio (radio_init, radio_send, ...)       │
│  - OBDH (obdh_init, obdh_read_request, ...)  │
│  - Antenna (antenna_init, antenna_deploy)    │
│  - Power Sensor (power_sensor_read_voltage)  │
│  - Watchdog (watchdog_reset)                 │
│  - LEDs (leds_init, leds_toggle)             │
└───────────────┬───────────────────────────────┘
                │
┌───────────────▼───────────────────────────────┐
│         Driver Layer                          │
│  - SPI Master (spi_init, spi_write, ...)     │
│  - SPI Slave (spi_slave_dma_write, ...)      │
│  - I2C (i2c_init, i2c_read, ...)             │
│  - UART (uart_init, uart_write, ...)         │
│  - GPIO (gpio_set_pin, gpio_get_pin)         │
│  - Si446x Radio IC Driver                    │
│  - INA22x Power Sensor Driver                │
│  - ISIS Antenna Driver                       │
└───────────────┬───────────────────────────────┘
                │
┌───────────────▼───────────────────────────────┐
│         Hardware Abstraction Layer (HAL)      │
│  - MSP430 Peripheral Drivers                 │
│  - Register-level access                     │
│  - Clock configuration                       │
│  - Interrupt handlers                        │
└───────────────────────────────────────────────┘
```

---

### Directory Structure

```
firmware/
├── main.c                    # Entry point, task creation
├── app/                      # Application layer
│   ├── tasks/               # FreeRTOS task implementations
│   ├── structs/             # Data structures (ttc_data)
│   └── libs/                # Application libraries (NGHam)
├── devices/                  # Device abstraction layer
│   ├── obdh/
│   ├── radio/
│   ├── antenna/
│   ├── power_sensor/
│   └── ...
├── drivers/                  # Driver layer
│   ├── spi/
│   ├── i2c/
│   ├── uart/
│   ├── si446x/
│   └── ...
├── system/                   # System services
│   ├── system.c/h           # System management
│   ├── clocks.c/h           # Clock configuration
│   ├── cmdpr.c/h            # CMDPR protocol
│   └── sys_log/             # Logging system
├── freertos/                # FreeRTOS kernel
├── hal/                     # MSP430 HAL
└── config/                  # Configuration files
    ├── config.h            # Feature configuration
    └── FreeRTOSConfig.h    # RTOS configuration
```

---

## System Initialization Sequence

### Boot Flow

```
┌─────────────────────┐
│   Power-On Reset    │
└──────────┬──────────┘
           │
┌──────────▼──────────┐
│   MSP430 Startup    │
│   - Clock init      │
│   - Watchdog config │
└──────────┬──────────┘
           │
┌──────────▼──────────┐
│   main()            │
│   - Create tasks    │
│   - Start scheduler │
└──────────┬──────────┘
           │
┌──────────▼──────────┐
│   Startup Task      │
│   - Init all        │
│   - Set event flag  │
└──────────┬──────────┘
           │
┌──────────▼──────────┐
│   All Tasks Run     │
│   - OBDH Server     │
│   - Uplink/Downlink │
│   - etc.            │
└─────────────────────┘
```

### main() Function

```c
int main(void) {
    // Stop watchdog during init
    watchdog_disable();

    // Initialize clocks (32 MHz)
    clocks_init();

    // Create event group for synchronization
    task_startup_status = xEventGroupCreate();

    // Create tasks
    xTaskCreate(task_startup, "Startup", 512, NULL, 1, NULL);
    xTaskCreate(task_obdh_server, "OBDH", 2000, NULL, 5, NULL);
    xTaskCreate(task_uplink, "Uplink", 2000, NULL, 3, NULL);
    xTaskCreate(task_downlink, "Downlink", 2000, NULL, 3, NULL);
    // ... create other tasks ...

    // Start FreeRTOS scheduler
    vTaskStartScheduler();

    // Should never reach here
    while(1);
}
```

---

## Memory Management

### Stack Usage

**Total Stack Memory**: ~10-15 KB
- OBDH: 2000 bytes
- Uplink: 2000 bytes
- Downlink: 2000 bytes
- Other tasks: ~500-1000 bytes each

**Stack Overflow Detection**: FreeRTOS can detect stack overflows via hooks

```c
void vApplicationStackOverflowHook(TaskHandle_t xTask, char *pcTaskName) {
    // Log error and reset
    sys_log_print("Stack overflow in task: ");
    sys_log_print(pcTaskName);
    system_reset();
}
```

---

### Heap Usage

**FreeRTOS Heap**: ~8 KB total
- Task control blocks
- Event groups
- Mutexes
- Dynamic allocations

**Heap Scheme**: heap_1.c (simple allocation, no free)

---

### Global Data

**ttc_data_buf**: ~2 KB
- Main telemetry structure
- Shared across all tasks

---

## Performance Optimization

### Tips for Efficient Task Design

1. **Minimize Critical Sections**: Keep them short (<100 µs)
2. **Use Delays**: `vTaskDelay()` to free CPU for other tasks
3. **Appropriate Priorities**: Critical tasks (OBDH) get higher priority
4. **Avoid Busy-Waiting**: Use blocking calls instead of polling
5. **Stack Size**: Allocate enough but not excessive

### Example: Polling vs Blocking

**Bad** (Busy-wait polling):
```c
while(1) {
    if (radio_available()) {
        radio_recv(buffer, 256);
    }
    // No delay - wastes CPU
}
```

**Good** (Blocking with delay):
```c
while(1) {
    if (radio_available()) {
        radio_recv(buffer, 256, 1000);  // Timeout
    }
    vTaskDelay(pdMS_TO_TICKS(100));  // Free CPU
}
```

---

## Related Documentation

- [Datapath Documentation](01-datapath.md)
- [Interface Documentation](02-interfaces.md)
- [Protocol Documentation](04-protocols.md)

---

## Troubleshooting

### Task Not Running

**Symptoms**: Task appears frozen

**Causes**:
1. Waiting on event group that never sets
2. Mutex deadlock
3. Stack overflow

**Debug**:
- Enable FreeRTOS trace/debug features
- Check event group bits
- Increase stack size

---

### Priority Inversion

**Problem**: Low priority task holds mutex needed by high priority task

**Solution**: Use priority inheritance mutexes (default in FreeRTOS)

```c
mutex = xSemaphoreCreateMutex();  // Automatically uses priority inheritance
```

---

### Timing Issues

**Problem**: Task missing deadlines

**Causes**:
1. Priority too low
2. Execution time too long
3. Higher priority task monopolizing CPU

**Solutions**:
- Increase task priority
- Optimize execution time
- Add delays to higher priority tasks
