# TTC2 Firmware Data Paths and Communication Flows

## Overview

This document describes the data flow paths within the TTC2 firmware, showing how information moves between different components, tasks, and hardware interfaces. Understanding these paths is crucial for debugging, optimization, and system integration.

## Central Data Structure: TTC Data Buffer

All system telemetry and communication buffers converge in a central data structure (`ttc_data_t`) that serves as the single source of truth for the TTC module's state.

### TTC Data Buffer Structure

```c
typedef struct {
    // Device Identification
    uint8_t device_id;
    uint16_t hardware_version;
    uint32_t firmware_version;

    // System Telemetry (Updated every 1 second by read_sensors task)
    uint32_t timestamp;              // System time in seconds
    uint16_t temperature;            // Temperature in °C × 100
    uint16_t voltage;                // Voltage in mV
    uint16_t current;                // Current in mA
    uint16_t power;                  // Power in mW
    uint8_t last_reset_cause;        // Last system reset reason

    // Radio Telemetry
    radio_data_t radio;
    struct {
        uint32_t tx_packet_counter;  // Total packets transmitted
        uint32_t rx_packet_counter;  // Total packets received
        int16_t last_rssi;           // Last RSSI value in dBm
        uint8_t last_error;          // Last radio error code
    };

    // Antenna Telemetry
    antenna_telemetry_t antenna;
    struct {
        uint8_t status;              // Deployment status bits
        uint16_t temperature;        // Antenna temperature in °C × 100
        uint8_t deployed_flags;      // Individual antenna deployment flags
    };

    // Communication Buffers (Circular queues)
    transmission_buf_t down_buf;     // Downlink TX queue: 5 × 230 bytes
    transmission_buf_t up_buf;       // Uplink RX queue: 5 × 230 bytes
} ttc_data_t;
```

### Transmission Buffer Structure

```c
typedef struct {
    uint8_t packets[5][230];         // 5 packet slots, 230 bytes each
    uint8_t read_position;           // Current read pointer (0-4)
    uint8_t write_position;          // Current write pointer (0-4)
} transmission_buf_t;
```

## Data Flow Paths

### 1. Downlink Path (Ground Station ← Satellite)

```
┌───────────────────────────────────────────────────────────────┐
│                    DOWNLINK DATA FLOW                          │
└───────────────────────────────────────────────────────────────┘

┌─────────────────┐
│  OBDH Master    │  Sends TRANSMIT_PACKET command via SPI
│  (External)     │  Packet size: up to 220 bytes
└────────┬────────┘
         │ SPI Slave Interface (CMDPR Protocol)
         │ GPIO_PIN_69 (EN), GPIO_PIN_62 (RDY)
         ↓
┌─────────────────┐
│  OBDH Server    │  Priority 3, 500 ms period
│  Task           │  Receives command from OBDH
└────────┬────────┘
         │ obdh_read_request()
         │ Command: TRANSMIT_PACKET (0x03)
         ↓
┌─────────────────┐
│  ttc_data_buf   │  Central data structure
│  .down_buf      │  Circular buffer (5 × 230 bytes)
└────────┬────────┘
         │ downlink_add_packet()
         │ Updates write_position
         ↓
┌─────────────────┐
│ Downlink Mgr    │  Priority 3, 150 ms period
│  Task           │  Monitors down_buf for new packets
└────────┬────────┘
         │ downlink_get_packet()
         │ Reads from read_position
         ↓
┌─────────────────┐
│  NGHAM Encoder  │  Forward Error Correction (FEC)
│  (ngham_encode) │  Reed-Solomon + CCSDS scrambler
└────────┬────────┘
         │ Adds preamble, sync, CRC16
         │ Encoded packet ready for transmission
         ↓
┌─────────────────┐
│  Radio Device   │  Mutex-protected access (100 ms timeout)
│  radio_send()   │  LED_DOWNLINK set during TX
└────────┬────────┘
         │ si446x_tx_long_packet()
         │ SPI PORT 3, CS on GPIO_PIN_8
         ↓
┌─────────────────┐
│  Si446x/SX127x  │  RF Transceiver at 470 MHz
│  Radio IC       │  Transmits over RF
└────────┬────────┘
         │ RF Transmission
         ↓
    ┌──────────┐
    │  Ground  │
    │  Station │
    └──────────┘

```

**Timing and Flow Control:**
1. OBDH sends packet to TTC via SPI slave interface
2. OBDH Server task (500 ms period) processes command and adds to down_buf
3. Downlink Manager task (150 ms period) checks for packets in queue
4. If packet available, encode with NGHAM and transmit via radio
5. Radio returns to RX mode after transmission
6. LED_DOWNLINK indicates active transmission

### 2. Uplink Path (Ground Station → Satellite)

```
┌───────────────────────────────────────────────────────────────┐
│                     UPLINK DATA FLOW                           │
└───────────────────────────────────────────────────────────────┘

    ┌──────────┐
    │  Ground  │  Transmits RF packet
    │  Station │
    └────┬─────┘
         │ RF Reception at 470 MHz
         ↓
┌─────────────────┐
│  Si446x/SX127x  │  Radio IC in RX mode
│  Radio IC       │  Continuous receive monitoring
└────────┬────────┘
         │ Interrupt on packet received
         │ SPI PORT 3, CS on GPIO_PIN_8
         ↓
┌─────────────────┐
│  Radio Device   │  Mutex-protected access
│  radio_recv()   │  LED_UPLINK set during RX
└────────┬────────┘
         │ si446x_receive()
         │ Read raw packet from radio FIFO
         ↓
┌─────────────────┐
│ Uplink Manager  │  Priority 3, 300 ms period
│  Task           │  Monitors for received packets
└────────┬────────┘
         │ Reads packet from radio
         ↓
┌─────────────────┐
│  NGHAM Decoder  │  Error correction and validation
│  (ngham_decode) │  CRC16 check, Reed-Solomon decode
└────────┬────────┘
         │ Strips preamble/sync
         │ Returns payload only
         ↓
┌─────────────────┐
│  ttc_data_buf   │  Central data structure
│  .up_buf        │  Circular buffer (5 × 230 bytes)
└────────┬────────┘
         │ uplink_add_packet()
         │ Updates write_position
         ↓
┌─────────────────┐
│  OBDH Server    │  Priority 3, 500 ms period
│  Task           │  Waits for READ_FIRST_PACKET command
└────────┬────────┘
         │ Receives command from OBDH
         │ Command: READ_FIRST_PACKET (0x04)
         ↓
┌─────────────────┐
│  OBDH Response  │  uplink_get_packet()
│  via SPI        │  Reads from read_position
└────────┬────────┘
         │ SPI Slave, CMDPR Protocol
         │ obdh_send_response()
         ↓
┌─────────────────┐
│  OBDH Master    │  Receives packet for processing
│  (External)     │
└─────────────────┘

```

**Timing and Flow Control:**
1. Radio continuously monitors for incoming RF packets
2. On packet reception, radio generates interrupt
3. Uplink Manager task (300 ms period) reads packet from radio
4. Packet is decoded with NGHAM (error correction, validation)
5. Valid packet added to up_buf circular queue
6. OBDH polls for packets using READ_FIRST_PACKET command
7. OBDH Server responds with packet data via SPI

### 3. OBDH Command/Parameter Path

```
┌───────────────────────────────────────────────────────────────┐
│              OBDH COMMAND/PARAMETER FLOW                       │
└───────────────────────────────────────────────────────────────┘

┌─────────────────┐
│  OBDH Master    │  Master device (external MCU)
│  (External)     │
└────────┬────────┘
         │ CMDPR Protocol Request
         │ SPI Slave Interface
         │ EN: GPIO_PIN_69, RDY: GPIO_PIN_62
         ↓
┌─────────────────┐
│  SPI Slave      │  Passive receiver
│  Driver         │  Interrupt-driven
└────────┬────────┘
         │ RX buffer populated
         │ Packet up to 220 bytes
         ↓
┌─────────────────┐
│  OBDH Server    │  Priority 3, 500 ms period
│  Task           │
└────────┬────────┘
         │ obdh_read_request()
         │ Parse CMDPR packet
         ↓
         │
         ├─────────────┬──────────────┬──────────────┐
         ↓             ↓              ↓              ↓
    ┌────────┐   ┌─────────┐   ┌──────────┐  ┌──────────┐
    │ READ_  │   │ WRITE_  │   │TRANSMIT_ │  │READ_FIRST│
    │ PARAM  │   │ PARAM   │   │ PACKET   │  │ _PACKET  │
    │ (0x01) │   │ (0x02)  │   │ (0x03)   │  │  (0x04)  │
    └───┬────┘   └────┬────┘   └─────┬────┘  └────┬─────┘
        │             │               │            │
        ↓             ↓               ↓            ↓
┌──────────────────────────────────────────────────────────┐
│                  ttc_data_buf Access                      │
│  - 24 parameters available (ID, versions, telemetry,     │
│    radio stats, antenna status, buffer positions)        │
└──────────────────────────────────────────────────────────┘
        │             │               │            │
        ↓             ↓               ↓            ↓
    Read value   Write value    Add to down_buf  Get from up_buf
        │             │               │            │
        └─────────────┴───────────────┴────────────┘
                      ↓
              ┌──────────────┐
              │ CMDPR Response│
              │ Package       │
              └──────┬───────┘
                     │ obdh_send_response()
                     │ SPI Slave TX buffer
                     ↓
              ┌──────────────┐
              │  OBDH Master │
              │  (External)  │
              └──────────────┘

```

**CMDPR Commands:**

1. **READ_PARAM (0x01)**:
   - Read telemetry or status parameter
   - 24 parameters available (0-23)
   - Returns: 8/16/32-bit value depending on parameter

2. **WRITE_PARAM (0x02)**:
   - Write configuration parameter
   - Limited writable parameters
   - Returns: Status code

3. **TRANSMIT_PACKET (0x03)**:
   - Queue packet for downlink transmission
   - Adds to down_buf circular queue
   - Returns: Status code

4. **READ_FIRST_PACKET (0x04)**:
   - Retrieve received uplink packet
   - Removes from up_buf circular queue
   - Returns: Packet data (up to 220 bytes)

**Parameter IDs (0-23)**:
- Device identification (ID, HW/FW version)
- System telemetry (voltage, current, temperature, time)
- Radio status (TX/RX counters, RSSI, last error)
- Antenna status (deployment state, temperature)
- Buffer status (downlink/uplink read/write positions)

### 4. Sensor Data Collection Path

```
┌───────────────────────────────────────────────────────────────┐
│                SENSOR DATA COLLECTION FLOW                     │
└───────────────────────────────────────────────────────────────┘

        ┌────────────────┐
        │ Read Sensors   │  Priority 2, 1000 ms period
        │  Task          │  Periodic telemetry collection
        └────────┬───────┘
                 │
                 │ Parallel sensor reads every 1 second
                 │
    ┌────────────┼────────────┬─────────────┬──────────────┐
    ↓            ↓            ↓             ↓              ↓
┌────────┐  ┌────────┐  ┌──────────┐  ┌─────────┐  ┌──────────┐
│Temp    │  │Power   │  │ Antenna  │  │ Radio   │  │ System   │
│Sensor  │  │Sensor  │  │ Status   │  │ Status  │  │ Time     │
│(ADC)   │  │(I2C)   │  │ (I2C)    │  │         │  │          │
└───┬────┘  └───┬────┘  └────┬─────┘  └────┬────┘  └────┬─────┘
    │           │             │             │            │
    │ 12-bit    │ INA220/226  │ ISIS        │ Si446x     │ Internal
    │ ADC       │ I2C PORT 0  │ I2C PORT 2  │ queries    │ counter
    │ read      │ 100/400 kHz │ addr 0x31/  │            │
    │           │             │ 0x32        │            │
    └───┬───────┴─────┬───────┴─────┬───────┴────┬───────┴─────┘
        │             │             │            │
        │  temp_sensor_get_temp_c()                      │
        │  power_sensor_read() for voltage/current/power │
        │  antenna_get_data() for status and temp        │
        │  radio_get_rssi(), radio_get_temperature()     │
        │  time_control_get_time()                       │
        │                                                 │
        └─────────────────┬───────────────────────────────┘
                          ↓
                  ┌──────────────┐
                  │ ttc_data_buf │  Central telemetry buffer
                  │              │  Updated atomically
                  └──────┬───────┘
                         │
                         │ Available to all tasks
                         │
         ┌───────────────┼──────────────────┐
         ↓               ↓                  ↓
    ┌─────────┐   ┌────────────┐    ┌────────────┐
    │ OBDH    │   │  Downlink  │    │  System    │
    │ Server  │   │  Manager   │    │  Monitor   │
    │         │   │            │    │  Tasks     │
    └─────────┘   └────────────┘    └────────────┘

```

**Sensor Update Frequency:**
- **Period**: 1000 ms (1 Hz)
- **Priority**: 2 (medium)
- **Initial Delay**: 200 ms after startup

**Sensors Monitored:**
1. **Temperature Sensor** (ADC): System temperature in °C × 100
2. **Power Sensor** (INA220/226): Voltage (mV), current (mA), power (mW)
3. **Antenna Controller**: Deployment status, antenna temperature
4. **Radio Module**: RSSI, temperature, error codes
5. **System Time**: Uptime counter

### 5. System Initialization Flow

```
┌───────────────────────────────────────────────────────────────┐
│                SYSTEM INITIALIZATION FLOW                      │
└───────────────────────────────────────────────────────────────┘

                        ┌────────────┐
                        │ Power-On / │
                        │   Reset    │
                        └──────┬─────┘
                               ↓
                        ┌────────────┐
                        │   main()   │
                        └──────┬─────┘
                               │ Initialize watchdog
                               ↓
                        ┌────────────┐
                        │  Clock     │
                        │  Setup     │  MCLK=32MHz, SMCLK=32MHz
                        └──────┬─────┘  ACLK=32.768kHz
                               │
                               ↓
                        ┌────────────┐
                        │  Create    │
                        │  13 Tasks  │
                        └──────┬─────┘
                               │
                               ↓
                        ┌────────────┐
                        │  Start     │
                        │ FreeRTOS   │
                        │ Scheduler  │
                        └──────┬─────┘
                               │
                               ↓
                    ┌──────────────────┐
                    │  Startup Task    │  Priority 4 (highest)
                    │  (One-shot)      │
                    └──────┬───────────┘
                           │
                           │ Initialize all drivers and devices
                           │
        ┌──────────────────┼──────────────────┬─────────────────┐
        ↓                  ↓                  ↓                 ↓
┌──────────────┐  ┌──────────────┐  ┌──────────────┐  ┌────────────┐
│ GPIO Driver  │  │  SPI Driver  │  │  I2C Driver  │  │UART Driver │
│  (70 pins)   │  │  (6 ports)   │  │  (3 ports)   │  │ (3 ports)  │
└──────┬───────┘  └──────┬───────┘  └──────┬───────┘  └──────┬─────┘
       │                 │                 │                 │
       └─────────────────┴─────────────────┴─────────────────┘
                         ↓
        ┌────────────────────────────────────────┐
        │   Device Layer Initialization          │
        └────────┬───────────────────────────────┘
                 │
    ┌────────────┼────────────┬─────────────┬──────────────┐
    ↓            ↓            ↓             ↓              ↓
┌────────┐  ┌────────┐  ┌──────────┐  ┌─────────┐  ┌──────────┐
│ Radio  │  │Antenna │  │ Power    │  │ OBDH    │  │Watchdog  │
│ Device │  │ Device │  │ Sensor   │  │Interface│  │  Timer   │
└───┬────┘  └───┬────┘  └────┬─────┘  └────┬────┘  └────┬─────┘
    │           │             │             │            │
    └───────────┴─────────────┴─────────────┴────────────┘
                              ↓
                    ┌──────────────────┐
                    │  Start Radio in  │
                    │    RX Mode       │
                    └─────────┬────────┘
                              │
                              ↓
                    ┌──────────────────┐
                    │ Set Event Flag:  │
                    │TASK_STARTUP_DONE │
                    └─────────┬────────┘
                              │
                              ↓
                    ┌──────────────────┐
                    │  All Other Tasks │
                    │   Start Running  │
                    │   (12 tasks)     │
                    └──────────────────┘

```

**Initialization Sequence:**
1. Watchdog configured first to prevent resets
2. Clock system configured (32 MHz MCLK, 32.768 kHz ACLK)
3. All 13 FreeRTOS tasks created but blocked
4. Startup task runs (priority 4 - highest)
5. Drivers initialized: GPIO → SPI → I2C → UART → ADC
6. Devices initialized: Radio → Antenna → Sensors → OBDH → Watchdog
7. Radio started in RX mode
8. Event flag set: `TASK_STARTUP_DONE`
9. All other tasks unblock and begin execution

### 6. System Heartbeat and Monitoring Flow

```
┌───────────────────────────────────────────────────────────────┐
│              SYSTEM MONITORING DATA FLOW                       │
└───────────────────────────────────────────────────────────────┘

┌─────────────────┐     ┌─────────────────┐     ┌─────────────────┐
│  Heartbeat      │     │ Watchdog Reset  │     │  System Reset   │
│  Task           │     │  Task           │     │  Task           │
│  (500 ms)       │     │  (1000 ms)      │     │  (10000 ms)     │
│  Priority 2     │     │  Priority 2     │     │  Priority 2     │
└────────┬────────┘     └────────┬────────┘     └────────┬────────┘
         │                       │                       │
         │ Toggle LED            │ Reset WDT             │ Monitor
         │ Monitor health        │ gpio_toggle(MR_PIN)   │ reset conditions
         ↓                       ↓                       ↓
┌──────────────────────────────────────────────────────────────┐
│              System Status Indicators                         │
│  - LED status updates                                         │
│  - Watchdog timer reset (prevents system reset)              │
│  - Reset condition monitoring                                │
└──────────────────────────────────────────────────────────────┘

┌─────────────────┐     ┌─────────────────┐
│  Radio Reset    │     │  Time Control   │
│  Task           │     │  Task           │
│  (5000 ms)      │     │  (500 ms)       │
│  Priority 2     │     │  Priority 2     │
└────────┬────────┘     └────────┬────────┘
         │                       │
         │ Check radio           │ Update system
         │ health                │ time counter
         │ Reinit if needed      │
         ↓                       ↓
┌──────────────────────────────────────────────────────────────┐
│              System Health Maintenance                        │
│  - Radio fault recovery                                       │
│  - System time synchronization                               │
│  - Continuous operation assurance                            │
└──────────────────────────────────────────────────────────────┘

```

### 7. Antenna Deployment Flow

```
┌───────────────────────────────────────────────────────────────┐
│              ANTENNA DEPLOYMENT DATA FLOW                      │
└───────────────────────────────────────────────────────────────┘

┌─────────────────┐
│  Antenna Deploy │  Priority 1 (lowest), 5000 ms period
│  Task           │  Manages deployment sequence
└────────┬────────┘
         │
         ↓ Check deployment conditions
         │ - Time since boot > hibernation period (60 min)
         │ - Deployment not yet complete
         │ - Attempt counter < max attempts (10)
         │
         ↓
┌─────────────────┐
│  I2C Command    │  I2C PORT 2, addresses 0x31/0x32
│  to ISIS        │  EN: GPIO_PIN_69, RDY: GPIO_PIN_62
│  Antenna        │
└────────┬────────┘
         │
         ├─ Independent Deploy: 10 sec burn time per element
         │   OR
         └─ Sequential Deploy: 20 sec burn time (all elements)
         │
         ↓
┌─────────────────┐
│  ISIS Antenna   │  Hardware deployment controller
│  Controller     │  4 independent antenna elements
└────────┬────────┘
         │
         ↓ Deployment command executed
         │ Burn wire activated
         │
         ↓
┌─────────────────┐
│  Read Antenna   │  Priority 1, 10000 ms period
│  Task           │  Monitors deployment status
└────────┬────────┘
         │
         ↓ antenna_get_data()
         │ Read status bits, temperature
         │
         ↓
┌─────────────────┐
│  ttc_data_buf   │  Update antenna telemetry
│  .antenna       │  - deployment status
│                 │  - temperature
│                 │  - deployed flags
└─────────────────┘

```

**Deployment Parameters:**
- **Independent Deploy Burn Time**: 10 seconds (CONFIG_ANTENNA_INDEP_DEPLOY_BURN_TIME_SEC)
- **Sequential Deploy Burn Time**: 20 seconds (CONFIG_ANTENNA_SEQ_DEPLOY_BURN_TIME_SEC)
- **Max Deployment Attempts**: 10 (CONFIG_ANTENNA_DEPLOYMENT_ATTEMPTS)
- **Hibernation Period**: 60 minutes (CONFIG_ANTENNA_DEPLOYMENT_HIBERNATION_MIN)

## Timing Diagrams

### Typical Downlink Sequence

```
Time →

OBDH Server (500ms):     ─┐  ┌─┐  ┌─┐  ┌─┐  ┌─┐  ┌─┐  ┌─┐
                          │  │ │  │ │  │ │  │ │  │ │  │ │
                          └──┘ └──┘ └──┘ └──┘ └──┘ └──┘ └──
                               ↑
                               Add packet to down_buf

Downlink Mgr (150ms):    ─┐┌┐┌┐┌┐┌┐┌┐┌┐┌┐┌┐┌┐┌┐┌┐┌┐┌┐┌┐┌┐
                          ││││││││││││││││││││││││││││││
                          └┘└┘└┘└┘└┘└┘└┘└┘└┘└┘└┘└┘└┘└┘└┘
                                 ↑
                                 Encode and transmit packet

Radio TX:                ────────────█████████──────────────
                                     TX Active (LED ON)

0ms    500ms   1000ms  1500ms  2000ms  2500ms  3000ms
```

### Typical Uplink Sequence

```
Time →

Radio RX:                ██████████████████████████████████
                         Continuous RX monitoring
                              ↓
                              Packet received (interrupt)

Uplink Mgr (300ms):      ─┐  ┌─┐  ┌─┐  ┌─┐  ┌─┐  ┌─┐  ┌─┐
                          │  │ │  │ │  │ │  │ │  │ │  │ │
                          └──┘ └──┘ └──┘ └──┘ └──┘ └──┘ └──
                               ↑
                               Decode and store packet

OBDH Server (500ms):     ─┐  ┌─┐  ┌─┐  ┌─┐  ┌─┐  ┌─┐  ┌─┐
                          │  │ │  │ │  │ │  │ │  │ │  │ │
                          └──┘ └──┘ └──┘ └──┘ └──┘ └──┘ └──
                                    ↑
                                    OBDH reads packet

0ms    500ms   1000ms  1500ms  2000ms  2500ms  3000ms
```

## Data Flow Summary

### High-Traffic Paths
1. **Radio ↔ Downlink/Uplink Managers**: Continuous packet flow
2. **OBDH ↔ TTC Data Buffer**: Frequent telemetry reads and commands
3. **Sensors → TTC Data Buffer**: Periodic updates (1 Hz)

### Low-Traffic Paths
1. **Antenna Deployment**: Infrequent, event-driven
2. **System Reset Monitoring**: Continuous but low bandwidth
3. **Time Control**: Periodic but minimal data

### Critical Paths (Require Timing Guarantees)
1. **Radio TX/RX**: Must complete within radio timeout periods
2. **Watchdog Reset**: Must execute within WDT window
3. **OBDH Communication**: Must respond within SPI timeout

### Buffer Sizes and Limits

| Buffer | Size | Purpose | Overflow Handling |
|--------|------|---------|-------------------|
| Downlink Queue | 5 × 230 bytes | TX packet queue | Circular buffer, oldest overwritten |
| Uplink Queue | 5 × 230 bytes | RX packet queue | Circular buffer, oldest overwritten |
| Radio TX FIFO | 128 bytes | Hardware TX buffer | Managed by Si446x driver |
| Radio RX FIFO | 128 bytes | Hardware RX buffer | Managed by Si446x driver |
| SPI Slave RX | 220 bytes | OBDH command buffer | Single packet, processed immediately |
| UART TX/RX | Configurable | Debug logging | Circular buffer |

## Mutex and Synchronization

### Radio Mutex
- **Purpose**: Prevent concurrent access to Si446x radio
- **Timeout**: 100 ms
- **Protected Operations**: TX, RX, configuration, register access

### Event Groups
- **TASK_STARTUP_DONE**: Signals completion of initialization
- **Used by**: All tasks except startup task wait for this event

### Critical Sections
- **TTC Data Buffer Access**: Some fields require atomic updates
- **Circular Buffer Pointers**: Read/write pointers must be updated atomically

## Error Handling and Recovery

### Radio Communication Errors
1. **TX Timeout**: Radio reset task detects and reinitializes
2. **RX CRC Error**: Packet discarded, NGHAM decoder reports error
3. **Mutex Timeout**: Error logged, operation aborted

### OBDH Communication Errors
1. **SPI Timeout**: Command ignored, error logged
2. **Invalid Command**: Error response sent to OBDH
3. **Buffer Overflow**: Packet rejected

### Sensor Read Errors
1. **I2C Timeout**: Previous value retained, error logged
2. **ADC Error**: Retry on next cycle
3. **Invalid Data**: Value marked as invalid in telemetry

## Performance Characteristics

### Latency
- **OBDH Command Response**: < 500 ms (limited by task period)
- **Downlink Packet TX**: < 150 ms after queuing (limited by task period)
- **Uplink Packet Available**: < 300 ms after RF reception
- **Sensor Telemetry Update**: < 1000 ms (1 Hz update rate)

### Throughput
- **Radio TX**: Depends on air data rate and packet size
- **Radio RX**: Continuous monitoring, limited by packet rate
- **SPI Slave**: Up to 220 bytes per transaction
- **I2C**: 100 kHz or 400 kHz (device dependent)

### CPU Utilization
- Dominated by FreeRTOS task scheduling overhead
- Radio operations are blocking during TX/RX
- Sensor reads are relatively fast (< 10 ms each)

## References

- System Architecture: [FIRMWARE_ARCHITECTURE.md](FIRMWARE_ARCHITECTURE.md)
- Pin Assignments: [PIN_MAPPING.md](PIN_MAPPING.md)
- Interface Details: [INTERFACES.md](INTERFACES.md)
- CMDPR Protocol: `/firmware/system/cmdpr.h`
- TTC Data Structure: `/firmware/app/structs/ttc_data.h`
- NGHAM Protocol: `/firmware/app/libs/ngham-1.0/`
