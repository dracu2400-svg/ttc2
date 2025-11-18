# TTC 2.0 Data Path Documentation

## Overview

This document describes the data flow paths through the TTC 2.0 firmware, from data acquisition to transmission, and from reception to command execution.

## Data Path Categories

The TTC 2.0 system has four primary data paths:

1. **Uplink Path**: Command reception from ground station
2. **Downlink Path**: Telemetry transmission to ground station
3. **Telemetry Collection Path**: Internal sensor data acquisition
4. **Inter-Subsystem Path**: Communication with OBDH and EPS

---

## 1. Uplink Data Path (Command Reception)

The uplink path handles telecommands from the ground station to the satellite.

### 1.1 Physical Layer

```
Ground Station
     ↓
   RF Signal (UHF/VHF)
     ↓
   Antenna
     ↓
   Radio Module (Si446x or SX127x)
     ↓
   SPI Interface
     ↓
   STM32 SPI Peripheral
```

### 1.2 Data Flow Diagram

```
┌──────────────┐
│   Antenna    │ ← RF Signal from Ground Station
└──────┬───────┘
       ↓
┌──────────────┐
│ Radio Module │ ← Demodulation, RSSI, Packet Detection
│  (Si446x/    │
│   SX127x)    │
└──────┬───────┘
       ↓ SPI (Interrupt-driven)
┌──────────────┐
│  SPI Driver  │ ← Hardware SPI read transaction
└──────┬───────┘
       ↓
┌──────────────┐
│ Radio Device │ ← Read FIFO, extract packet
│   Driver     │
└──────┬───────┘
       ↓ Raw Packet
┌──────────────┐
│ FSP Decoder  │ ← Frame synchronization, CRC check
└──────┬───────┘
       ↓ FSP Frame
┌──────────────┐
│ NGHam Decoder│ ← Forward Error Correction
└──────┬───────┘
       ↓ Decoded Data
┌──────────────┐
│ Uplink       │ ← Packet validation, type identification
│  Manager     │
│   (Task)     │
└──────┬───────┘
       ↓ Command Packet
┌──────────────┐
│  Command     │ ← Parse command ID and parameters
│  Processor   │
└──────┬───────┘
       ↓ Execute
┌──────────────┐
│ Subsystem    │ ← Radio config, antenna deploy, etc.
│  Actions     │
└──────────────┘
```

### 1.3 Data Transformations

| Stage | Input Format | Output Format | Error Handling |
|-------|--------------|---------------|----------------|
| **Radio RX** | RF signal | Raw bytes | RSSI threshold, CRC |
| **FSP Decode** | Raw bytes | FSP frame | Frame sync, CRC-16 |
| **NGHam Decode** | Encoded bytes | Decoded bytes | Reed-Solomon FEC |
| **Packet Parse** | Byte array | Packet struct | Type validation |
| **Command Exec** | Command struct | Action | Parameter validation |

### 1.4 Buffer Sizes

```c
#define RADIO_RX_BUFFER_SIZE      256   /* Radio FIFO size */
#define FSP_FRAME_MAX_SIZE        256   /* Max FSP frame */
#define NGHAM_DECODED_SIZE        220   /* NGHam payload */
#define UPLINK_QUEUE_SIZE         10    /* Command queue depth */
```

### 1.5 Timing

- **Radio Interrupt Latency**: < 10 µs
- **SPI Read Transfer**: ~50 µs (256 bytes @ 4 MHz)
- **FSP Decode**: < 100 µs
- **NGHam Decode**: < 2 ms
- **Total Uplink Latency**: < 5 ms (interrupt to command execution)

---

## 2. Downlink Data Path (Telemetry Transmission)

The downlink path sends telemetry and beacon data to the ground station.

### 2.1 Data Flow Diagram

```
┌──────────────┐
│  Sensors /   │ ← Temperature, voltage, current, etc.
│  Subsystems  │
└──────┬───────┘
       ↓ I2C / UART / Internal
┌──────────────┐
│   Sensor     │ ← Read sensor values
│   Drivers    │
└──────┬───────┘
       ↓ Sensor Data
┌──────────────┐
│ Read Sensors │ ← Periodic task (10s interval)
│   Task       │
└──────┬───────┘
       ↓ Store in struct
┌──────────────┐
│  Telemetry   │ ← ttc_data_buf structure
│  Structure   │
└──────┬───────┘
       ↓ Requested or Periodic
┌──────────────┐
│  Downlink    │ ← Build telemetry packet
│   Manager    │
│   (Task)     │
└──────┬───────┘
       ↓ FSAT Packet
┌──────────────┐
│ FSAT Packet  │ ← Add packet header, sequence number
│  Encoder     │
└──────┬───────┘
       ↓ Packet Bytes
┌──────────────┐
│ NGHam Encoder│ ← Apply FEC encoding
└──────┬───────┘
       ↓ Encoded Data
┌──────────────┐
│ FSP Framing  │ ← Add sync bytes, CRC-16
└──────┬───────┘
       ↓ FSP Frame
┌──────────────┐
│ Radio Device │ ← Load TX FIFO
│   Driver     │
└──────┬───────┘
       ↓ SPI Write
┌──────────────┐
│  SPI Driver  │ ← Hardware SPI write transaction
└──────┬───────┘
       ↓
┌──────────────┐
│ Radio Module │ ← Modulation, PA, TX
│  (Si446x/    │
│   SX127x)    │
└──────┬───────┘
       ↓
┌──────────────┐
│   Antenna    │ → RF Signal to Ground Station
└──────────────┘
```

### 2.2 Telemetry Data Structure

```c
typedef struct {
    /* System Information */
    uint16_t reset_counter;
    uint8_t  reset_cause;
    uint32_t system_time;
    uint8_t  hw_version;

    /* Radio Telemetry */
    int16_t  radio_rssi;
    uint16_t radio_packets_received;
    uint16_t radio_packets_transmitted;
    uint8_t  radio_last_valid_tc;

    /* Power Telemetry */
    uint16_t voltage_battery;
    int16_t  current_radio;
    int16_t  temperature_mcu;
    int16_t  temperature_radio;

    /* Antenna Status */
    uint8_t  antenna_status;
    uint8_t  antenna_deployment_attempts;

    /* OBDH Interface */
    uint16_t obdh_packets_received;
    uint16_t obdh_packets_transmitted;

    /* EPS Interface */
    uint16_t eps_packets_received;
    uint16_t eps_packets_transmitted;
} ttc_data_t;
```

### 2.3 Packet Types

| Type ID | Name | Size | Description |
|---------|------|------|-------------|
| 0x01 | **Telemetry** | ~60 bytes | Full telemetry packet |
| 0x02 | **Beacon** | ~20 bytes | Minimal status beacon |
| 0x03 | **Ping Response** | ~10 bytes | Command acknowledgment |
| 0x04 | **Data Download** | Variable | Stored data retrieval |

### 2.4 Error Correction

**NGHam Parameters:**
- **RS Code**: (31, 23) Reed-Solomon
- **Overhead**: ~35%
- **Correctable Errors**: Up to 4 symbol errors
- **Encoded Size**: 31 bytes per 23 bytes payload

### 2.5 Transmission Timing

```
Beacon Interval: 30 seconds (configurable)
Telemetry on Command: Immediate (< 100 ms latency)
Packet Construction Time: ~3 ms
Radio TX Time: ~50 ms (@ 1200 bps)
Total Downlink Cycle: ~60 ms
```

---

## 3. Telemetry Collection Path

Internal data acquisition from sensors and subsystems.

### 3.1 Data Flow Diagram

```
┌─────────────────────────────────────────────────┐
│           Sensor Reading Task (10s)             │
└────────┬────────────────────────────────────────┘
         ↓
    ┌────────┐    ┌─────────┐    ┌──────────┐
    │  I2C   │    │  UART   │    │ Internal │
    │Sensors │    │Interface│    │ Sensors  │
    └───┬────┘    └────┬────┘    └─────┬────┘
        ↓              ↓                ↓
   ┌────────────────────────────────────────┐
   │      Temperature Sensors (I2C)         │
   │      - TMP102: MCU temp                │
   │      - Onboard sensors                 │
   └───────────────┬────────────────────────┘
                   ↓
   ┌────────────────────────────────────────┐
   │    Power Monitors (I2C)                │
   │    - INA220: Battery voltage           │
   │    - INA226: Radio current             │
   └───────────────┬────────────────────────┘
                   ↓
   ┌────────────────────────────────────────┐
   │       Radio Status (SPI)               │
   │       - RSSI from last packet          │
   │       - Temperature                    │
   │       - TX/RX counters                 │
   └───────────────┬────────────────────────┘
                   ↓
   ┌────────────────────────────────────────┐
   │     System Metrics (Internal)          │
   │     - Free heap size                   │
   │     - Stack watermarks                 │
   │     - Task execution time              │
   └───────────────┬────────────────────────┘
                   ↓
              ┌──────────┐
              │ Store in │
              │ttc_data  │
              │ structure│
              └──────────┘
```

### 3.2 Sensor Interfaces

#### I2C Sensors (400 kHz)
```c
/* INA220/226 - Voltage/Current Monitor */
Address: 0x40-0x4F
Registers:
  - 0x02: Bus Voltage (16-bit)
  - 0x04: Current (16-bit, signed)
  - 0x03: Power (16-bit)

/* TMP102 - Temperature Sensor */
Address: 0x48-0x4B
Registers:
  - 0x00: Temperature (12-bit, 0.0625°C resolution)

/* Read Sequence */
1. I2C Start
2. Send device address + W
3. Send register address
4. I2C Repeated Start
5. Send device address + R
6. Read 2 bytes (MSB first)
7. I2C Stop
```

#### Radio Status (SPI)
```c
/* Si446x Radio Status */
- Read via SPI command 0x20 (GET_MODEM_STATUS)
- Returns RSSI, frequency offset, sync status
- Polling interval: 10s

/* SX127x Radio Status */
- Read register 0x1B (RSSI current value)
- Read register 0x1C (RSSI last packet)
- Continuous update
```

### 3.3 Data Update Rates

| Data Source | Update Rate | Interface | Priority |
|-------------|-------------|-----------|----------|
| Battery Voltage | 10 s | I2C | Medium |
| Radio Current | 10 s | I2C | Medium |
| MCU Temperature | 10 s | I2C | Low |
| Radio RSSI | On RX | SPI | High |
| System Time | 1 s | Internal | High |
| Heap/Stack | 60 s | Internal | Low |

---

## 4. Inter-Subsystem Communication Path

Communication between TTC and other satellite subsystems (OBDH and EPS).

### 4.1 OBDH Interface (UART)

```
┌──────────────┐         UART          ┌──────────────┐
│     OBDH     │ ←─── Request/Data ──→ │   TTC OBDH   │
│  Subsystem   │                        │  Server Task │
└──────────────┘                        └──────┬───────┘
                                               ↓
                                        ┌──────────────┐
                                        │ Process Data │
                                        │ - Commands   │
                                        │ - Telemetry  │
                                        └──────────────┘
```

**Protocol**: Custom binary protocol
**Baud Rate**: 115200 bps
**Data Format**: 8N1 (8 data bits, no parity, 1 stop bit)

#### OBDH Packet Format
```
┌─────┬─────┬──────┬─────────┬─────┐
│ SOF │ LEN │ TYPE │ PAYLOAD │ CRC │
└─────┴─────┴──────┴─────────┴─────┘
  1B    1B     1B    0-255B    2B
```

- **SOF**: Start of Frame (0x7E)
- **LEN**: Payload length
- **TYPE**: Message type
  - 0x01: Command from OBDH
  - 0x02: Telemetry request
  - 0x03: Status update
- **PAYLOAD**: Message data
- **CRC**: CRC-16 CCITT

### 4.2 EPS Interface (UART)

```
┌──────────────┐         UART          ┌──────────────┐
│     EPS      │ ←─── Power Data ────→ │   TTC EPS    │
│  Subsystem   │                        │  Server Task │
└──────────────┘                        └──────┬───────┘
                                               ↓
                                        ┌──────────────┐
                                        │  Store Power │
                                        │  Telemetry   │
                                        └──────────────┘
```

**Protocol**: Custom binary protocol
**Baud Rate**: 115200 bps

#### EPS Data Types
- Battery voltage and current
- Solar panel voltages
- Power bus status
- Low power warnings
- Shutdown requests

### 4.3 Inter-Task Communication (FreeRTOS)

Tasks communicate via FreeRTOS queues and semaphores.

```
┌────────────────┐     Queue      ┌──────────────────┐
│ Uplink Manager │ ──────────────→ │  Command Exec    │
└────────────────┘                 └──────────────────┘

┌────────────────┐    Semaphore   ┌──────────────────┐
│  Radio Task    │ ←─────────────→ │  SPI Driver      │
└────────────────┘                 └──────────────────┘

┌────────────────┐     Direct     ┌──────────────────┐
│ Sensor Task    │ ──────────────→ │ ttc_data_buf     │
└────────────────┘   Memory Access └──────────────────┘
```

#### Queue Sizes
```c
#define UPLINK_CMD_QUEUE_SIZE       10
#define DOWNLINK_PKT_QUEUE_SIZE     5
#define OBDH_MSG_QUEUE_SIZE         5
#define EPS_MSG_QUEUE_SIZE          5
```

---

## 5. Data Buffer Management

### 5.1 Static Buffers

```c
/* Radio TX/RX Buffers */
static uint8_t radio_tx_buffer[256];
static uint8_t radio_rx_buffer[256];

/* Protocol Buffers */
static uint8_t fsp_frame_buffer[256];
static uint8_t ngham_encode_buffer[256];
static uint8_t ngham_decode_buffer[256];

/* Telemetry Buffer */
static ttc_data_t ttc_data_buf;
```

### 5.2 Dynamic Allocation (FreeRTOS Heap)

```c
/* Task Creation */
xTaskCreate(task_function, "TaskName", STACK_SIZE, ...);
/* Stack sizes: 256-1024 words (1-4 KB) */

/* Queue Creation */
xQueueCreate(QUEUE_LENGTH, ITEM_SIZE);

/* Message Allocation */
void *msg = pvPortMalloc(size);
/* Free after use */
vPortFree(msg);
```

### 5.3 Memory Protection

- **Stack Overflow Detection**: FreeRTOS stack monitoring enabled
- **Heap Fragmentation**: Heap_4 allocator with coalescing
- **Buffer Overrun Protection**: Bounds checking in critical paths
- **Watchdog Protection**: Regular task check-ins

---

## 6. Error Handling and Recovery

### 6.1 Data Path Error Conditions

| Error Type | Detection | Recovery Action |
|------------|-----------|-----------------|
| **CRC Failure** | FSP decoder | Discard packet, log error |
| **FEC Uncorrectable** | NGHam decoder | Discard packet, increment counter |
| **Invalid Command** | Command parser | NACK response, log error |
| **Sensor Timeout** | I2C driver | Retry 3x, use last valid value |
| **Radio FIFO Overflow** | Interrupt flag | Clear FIFO, reinitialize |
| **Queue Full** | FreeRTOS return | Discard oldest, log warning |
| **Heap Exhausted** | Malloc failure | Free non-critical buffers |

### 6.2 Data Integrity Measures

1. **CRC Checks**: All packets have CRC protection
2. **FEC Encoding**: NGHam provides error correction
3. **Sequence Numbers**: Detect packet loss
4. **Timestamps**: Validate data freshness
5. **Range Checking**: Validate sensor readings
6. **Watchdog**: Detect system lockup

---

## 7. Performance Metrics

### 7.1 Throughput

| Path | Data Rate | Latency | Notes |
|------|-----------|---------|-------|
| **Uplink** | ~1200 bps | < 5 ms | Limited by RF link |
| **Downlink** | ~1200 bps | < 100 ms | Including FEC overhead |
| **I2C Sensors** | 400 kHz | 2-5 ms | Per sensor read |
| **SPI Radio** | 4 MHz | < 100 µs | 256-byte transfer |
| **UART OBDH** | 115200 bps | < 10 ms | Full-duplex |

### 7.2 CPU Utilization

```
Idle Task:          ~70%
Sensor Reading:     ~5%
Uplink Manager:     ~5%
Downlink Manager:   ~10%
OBDH Server:        ~3%
EPS Server:         ~2%
Heartbeat/WDT:      ~1%
Other Tasks:        ~4%
```

---

## 8. Debugging Data Paths

### 8.1 Debug Logging Points

```c
/* Uplink Path */
LOG_DEBUG("RX Packet: len=%d, rssi=%d", len, rssi);
LOG_DEBUG("FSP Decode: valid=%d", fsp_valid);
LOG_DEBUG("NGHam: errors_corrected=%d", errors);
LOG_DEBUG("Command: id=0x%02X", cmd_id);

/* Downlink Path */
LOG_DEBUG("TX Telemetry: seq=%d", seq_num);
LOG_DEBUG("NGHam Encode: size=%d", encoded_size);
LOG_DEBUG("Radio TX: power=%d dBm", power);

/* Sensor Path */
LOG_DEBUG("Temp: %d.%02d C", temp_int, temp_frac);
LOG_DEBUG("Voltage: %d mV", voltage);
```

### 8.2 Test Points

- **TP1**: SPI MOSI (Radio data out)
- **TP2**: SPI MISO (Radio data in)
- **TP3**: I2C SDA (Sensor data)
- **TP4**: UART TX (OBDH interface)
- **TP5**: GPIO Toggle (Task execution timing)

---

## References

- TTC 2.0 Protocol Specification
- NGHam Protocol: https://github.com/skagmo/ngham
- FSP Protocol Documentation
- FreeRTOS Queue Documentation

## Revision History

| Version | Date | Author | Description |
|---------|------|--------|-------------|
| 1.0 | 2024-11-18 | Port Team | Initial datapath documentation |
