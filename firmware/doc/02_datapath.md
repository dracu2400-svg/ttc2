# TTC 2.0 Firmware Datapath Documentation

## Document Information

- **Version**: 2.0 (STM32L476RG Port)
- **Date**: 2025
- **Author**: TTC 2.0 Development Team

---

## Table of Contents

1. [Overview](#overview)
2. [Uplink Datapath](#uplink-datapath)
3. [Downlink Datapath](#downlink-datapath)
4. [Inter-Module Communication](#inter-module-communication)
5. [Data Structures](#data-structures)
6. [Packet Formats](#packet-formats)

---

## 1. Overview

### 1.1 Purpose

This document describes the data flow through the TTC 2.0 firmware, from receiving ground station commands to transmitting telemetry back to Earth.

### 1.2 Communication Architecture

```
┌──────────────┐
│Ground Station│
└──────┬───────┘
       │ RF @ 437 MHz
       ↓
┌──────────────┐      UART/SPI     ┌──────────────┐
│ Radio Module │ ←────────────────→ │ STM32L476RG  │
│ (Si446x)     │                    │   TTC 2.0    │
└──────────────┘                    └──────┬───────┘
                                           │
                              ┌────────────┼────────────┐
                              │            │            │
                         UART/I2C     UART/I2C     UART/I2C
                              │            │            │
                        ┌─────▼────┐ ┌────▼─────┐ ┌───▼──────┐
                        │   OBDH   │ │   EPS    │ │ Antenna  │
                        │ Computer │ │  Module  │ │ System   │
                        └──────────┘ └──────────┘ └──────────┘
```

---

## 2. Uplink Datapath

### 2.1 Uplink Flow Overview

```
Ground Station
      ↓
  [RF Signal]
      ↓
Radio Transceiver (Si446x)
      ↓
  [Packet RX IRQ]
      ↓
Radio Driver (SPI/UART)
      ↓
Uplink Manager Task
      ↓
NGHam Decoder
      ↓
Command Parser
      ↓
├─→ TTC Command Handler
├─→ OBDH Command Forwarder
├─→ EPS Command Forwarder
└─→ Antenna Command Handler
```

### 2.2 Detailed Uplink Sequence

#### Step 1: Radio Reception

1. **Ground station** transmits command packet
2. **Si446x radio** receives RF signal
3. Radio asserts **NIRQ (interrupt)** GPIO pin
4. **ISR** notifies Uplink Manager task via semaphore

#### Step 2: Packet Retrieval

```c
/* In uplink manager task */
radio_rx_packet(&raw_packet, &packet_len);
```

- Reads packet from radio FIFO via SPI
- Packet includes preamble, sync word, payload, CRC

#### Step 3: Protocol Decoding

```c
ngham_decode(raw_packet, packet_len, &decoded_data, &decoded_len);
```

**NGHam Protocol**:
- Error-correcting code (Reed-Solomon)
- Packet structure validation
- CRC checking

#### Step 4: Command Parsing

```c
ttc_parse_command(decoded_data, decoded_len, &command);
```

Commands are identified by:
- **Command ID**: 1 byte
- **Data Length**: 1 byte
- **Payload**: Variable length
- **CRC**: 2 bytes

#### Step 5: Command Execution

Based on command ID, route to appropriate handler:

| Command ID | Handler | Action |
|------------|---------|--------|
| 0x10-0x1F | TTC Internal | Radio config, beacon control |
| 0x20-0x2F | OBDH Forward | Forward to OBDH via UART |
| 0x30-0x3F | EPS Forward | Forward to EPS via UART |
| 0x40-0x4F | Antenna | Deployment, status query |

#### Step 6: Response Generation

Some commands require acknowledgment:

```c
generate_ack(command_id, status);
downlink_queue_packet(&ack_packet);
```

### 2.3 Uplink Error Handling

| Error Type | Detection | Recovery |
|------------|-----------|----------|
| CRC Failure | Radio hardware | Discard packet |
| NGHam Decode Error | Reed-Solomon decoder | Request retransmit |
| Invalid Command | Command parser | Send NACK |
| Execution Failure | Command handler | Send error code |

---

## 3. Downlink Datapath

### 3.1 Downlink Flow Overview

```
Telemetry Sources
  ├─→ Periodic Sensor Reads
  ├─→ OBDH Data Requests
  ├─→ EPS Data Requests
  └─→ Event-triggered Data
         ↓
Downlink Manager Task
         ↓
    Packet Queue
         ↓
   NGHam Encoder
         ↓
  Radio Driver (SPI/UART)
         ↓
Radio Transceiver (Si446x)
         ↓
    [RF Signal]
         ↓
   Ground Station
```

### 3.2 Detailed Downlink Sequence

#### Step 1: Data Collection

Multiple sources generate telemetry:

```c
/* Sensor read task */
read_temperature(&temp);
read_power_monitor(&voltage, &current);
queue_telemetry_packet(TELEMETRY_SENSORS, &data);
```

Sources:
- **Periodic sensors**: Temperature, voltage, current
- **OBDH responses**: Commands forwarded from uplink
- **EPS responses**: Power system data
- **Beacon**: Periodic status broadcast

#### Step 2: Packet Queuing

```c
/* In downlink manager */
xQueueReceive(downlink_queue, &packet, portMAX_DELAY);
```

- **Queue**: FreeRTOS message queue
- **Capacity**: 10 packets
- **Priority**: Higher priority packets jump queue

#### Step 3: Protocol Encoding

```c
ngham_encode(payload, payload_len, &encoded_packet, &encoded_len);
```

**NGHam Encoding**:
- Adds error-correction (Reed-Solomon)
- Adds CRC
- Generates preamble and sync word

#### Step 4: Radio Transmission

```c
radio_tx_packet(encoded_packet, encoded_len);
```

- Writes packet to radio FIFO via SPI
- Radio transmits packet over RF
- Waits for TX complete interrupt

#### Step 5: Transmission Confirmation

```c
/* TX done ISR */
xSemaphoreGiveFromISR(tx_done_sem);

/* In downlink manager */
xSemaphoreTake(tx_done_sem, TX_TIMEOUT);
```

- Confirms successful transmission
- Removes packet from queue
- Updates statistics

### 3.3 Downlink Prioritization

| Priority | Packet Type | Frequency |
|----------|-------------|-----------|
| **High** | Command ACK/NACK | As needed |
| **High** | Critical Alerts | Event-triggered |
| **Medium** | OBDH/EPS Responses | Per request |
| **Low** | Periodic Telemetry | Every 30s |
| **Low** | Beacon | Every 60s |

---

## 4. Inter-Module Communication

### 4.1 OBDH Interface

**Protocol**: UART @ 115200 baud

**Datapath**:
```
TTC ←UART→ OBDH
```

**Message Format**:
```
┌──────┬────────┬─────────┬─────────┬─────┐
│ SOF  │ Length │ Command │ Payload │ CRC │
│(0x7E)│(1 byte)│(1 byte) │(N bytes)│(2 B)│
└──────┴────────┴─────────┴─────────┴─────┘
```

**Commands**:
- `0x01`: Request Telemetry
- `0x02`: Time Sync
- `0x03`: Mode Change
- `0x10-0xFF`: Application-specific

**Implementation**:
```c
/* In OBDH server task */
uart_read(UART_OBDH, &rx_byte, 1);
parse_obdh_packet(&rx_byte);
if (packet_complete) {
    process_obdh_command(&packet);
}
```

### 4.2 EPS Interface

**Protocol**: I2C @ 100 kHz

**Datapath**:
```
TTC (Master) ←I2C→ EPS (Slave @ 0x2B)
```

**Register Map**:
| Address | Register | Access |
|---------|----------|--------|
| 0x00 | Voltage | Read |
| 0x02 | Current | Read |
| 0x04 | Power | Read |
| 0x06 | Battery Status | Read |
| 0x10 | Enable Outputs | Write |

**Implementation**:
```c
/* In EPS server task */
uint16_t voltage;
i2c_read_reg(I2C_EPS, EPS_I2C_ADDR, REG_VOLTAGE, &voltage, 2);
```

### 4.3 Antenna Interface

**Protocol**: I2C @ 100 kHz

**Datapath**:
```
TTC (Master) ←I2C→ ISIS Antenna (Slave @ 0x31)
```

**Commands**:
- `0xA0`: Deploy Antenna 1
- `0xA1`: Deploy Antenna 2
- `0xA2`: Deploy Antenna 3
- `0xA3`: Deploy Antenna 4
- `0xC3`: Get Deployment Status

**Implementation**:
```c
/* In antenna deployment task */
i2c_write(I2C_ANTENNA, ANTENNA_ADDR, CMD_DEPLOY_1, 1);
delay_ms(100);
i2c_read(I2C_ANTENNA, ANTENNA_ADDR, &status, 1);
```

---

## 5. Data Structures

### 5.1 Radio Packet Structure

```c
typedef struct {
    uint8_t preamble[4];      /* Radio preamble */
    uint8_t sync_word[2];     /* Sync word (0x99, 0x9A) */
    uint8_t payload_len;      /* Length of payload */
    uint8_t payload[255];     /* NGHam encoded data */
    uint16_t crc;             /* CRC-16 */
} radio_packet_t;
```

### 5.2 NGHam Packet Structure

```c
typedef struct {
    uint8_t flags;            /* Packet flags */
    uint8_t size;             /* Payload size */
    uint8_t payload[220];     /* Application data */
    uint8_t parity[31];       /* Reed-Solomon parity */
} ngham_packet_t;
```

### 5.3 Telemetry Packet Structure

```c
typedef struct {
    uint8_t packet_id;        /* Telemetry type */
    uint32_t timestamp;       /* OBDH time (seconds) */
    union {
        struct {
            int16_t temperature;   /* °C * 100 */
            uint16_t voltage;      /* mV */
            uint16_t current;      /* mA */
        } sensors;

        struct {
            uint8_t obdh_data[32];
        } obdh_response;

        struct {
            uint16_t reset_count;
            uint32_t uptime;
            uint8_t radio_status;
        } beacon;
    } data;
    uint16_t crc;
} telemetry_packet_t;
```

---

## 6. Packet Formats

### 6.1 Uplink Command Packet

```
Byte Offset  Field           Size    Description
───────────────────────────────────────────────────────
0-3          Preamble        4       Radio preamble
4-5          Sync Word       2       0x99 0x9A
6            Length          1       Payload length
7            Command ID      1       Command identifier
8            Data Length     1       Payload data length
9-N          Payload         0-220   Command-specific data
N+1-N+2      CRC             2       CRC-16/CCITT
```

**Example**: Set Beacon Interval
```
Offset  Value   Meaning
──────────────────────────
0-3     [Preamble]
4-5     0x99 0x9A
6       0x06    Length = 6 bytes
7       0x12    Command: Set Beacon Interval
8       0x02    Data length = 2 bytes
9-10    0x00 0x3C  Interval = 60 seconds
11-12   [CRC]
```

### 6.2 Downlink Telemetry Packet

```
Byte Offset  Field           Size    Description
───────────────────────────────────────────────────────
0-3          Preamble        4       Radio preamble
4-5          Sync Word       2       0x99 0x9A
6            Length          1       Payload length
7            Packet ID       1       Telemetry type
8-11         Timestamp       4       Seconds since boot
12-N         Data            Varies  Type-specific data
N+1-N+2      CRC             2       CRC-16/CCITT
```

**Example**: Sensor Telemetry
```
Offset  Value      Meaning
────────────────────────────────
0-3     [Preamble]
4-5     0x99 0x9A
6       0x0C       Length = 12 bytes
7       0x01       Packet ID: Sensors
8-11    0x00001234 Timestamp = 4660 sec
12-13   0x0BB8     Temperature = 30.00°C
14-15   0x0CE4     Voltage = 3300 mV
16-17   0x012C     Current = 300 mA
18-19   [CRC]
```

### 6.3 Beacon Packet

Transmitted periodically (default: every 60 seconds)

```
Byte Offset  Field           Size    Description
───────────────────────────────────────────────────────
0-3          Preamble        4       Radio preamble
4-5          Sync Word       2       0x99 0x9A
6            Length          1       Payload length = 15
7            Packet ID       1       0xFF (Beacon)
8-11         Timestamp       4       Seconds since boot
12-13        Reset Count     2       Number of resets
14-17        Uptime          4       Seconds since last reset
18           Radio Status    1       Bit flags
19           Battery %       1       0-100%
20-21        CRC             2       CRC-16/CCITT
```

---

## 7. Data Flow Timing

### 7.1 Uplink Timing

```
┌─────────┐     ┌─────────┐     ┌─────────┐     ┌─────────┐
│ RF RX   │ →5ms│ SPI Read│ →2ms│ Decode  │ →1ms│ Execute │
│ 100ms   │     │         │     │         │     │         │
└─────────┘     └─────────┘     └─────────┘     └─────────┘
Total: ~110 ms from RF to command execution
```

### 7.2 Downlink Timing

```
┌─────────┐     ┌─────────┐     ┌─────────┐     ┌─────────┐
│ Generate│ →1ms│ Encode  │ →2ms│SPI Write│ →50ms│ RF TX   │
│         │     │         │     │         │     │ 50ms    │
└─────────┘     └─────────┘     └─────────┘     └─────────┘
Total: ~55 ms from data to RF transmission
```

### 7.3 Round-Trip Time

```
Ground → TTC → OBDH → TTC → Ground
  ↓       ↓      ↓       ↓      ↓
100ms   110ms  10ms   55ms   100ms
              ═══════════════════
              Total: ~375 ms
```

---

## 8. Buffer Management

### 8.1 RX Buffer

- **Size**: 256 bytes
- **Location**: SRAM1
- **Management**: Circular buffer with head/tail pointers
- **Overflow**: Oldest data discarded

### 8.2 TX Queue

- **Size**: 10 packets × 256 bytes = 2.5 KB
- **Location**: FreeRTOS heap
- **Management**: FreeRTOS message queue
- **Overflow**: New packets rejected

### 8.3 Flash Storage

- **Size**: 512 KB (external flash)
- **Usage**: Store downlink packets when TX busy
- **Management**: Circular buffer, overwrite oldest

---

## 9. Performance Metrics

| Metric | Value |
|--------|-------|
| **Uplink Throughput** | ~1 kbps |
| **Downlink Throughput** | ~1 kbps |
| **Packet Error Rate** | <1% (with NGHam FEC) |
| **Command Latency** | <500 ms |
| **Beacon Interval** | 60 seconds (configurable) |

---

**End of Document**
