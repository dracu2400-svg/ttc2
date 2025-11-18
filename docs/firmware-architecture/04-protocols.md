# TTC 2.0 Firmware Communication Protocols

## Overview

The TTC 2.0 firmware implements several communication protocols for reliable data exchange between subsystems and ground station. This document describes the CMDPR protocol (for OBDH communication) and the NGHam protocol (for RF links).

---

## CMDPR Protocol (Command Processor)

Location: `firmware/system/cmdpr.h`, `firmware/system/cmdpr.c`

### Purpose

CMDPR is a custom protocol for communication between the TTC module and the satellite's OBDH (On-Board Data Handling) computer over SPI slave interface.

### Packet Format

```
┌─────────┬─────────┬───────────┬──────────────┐
│ Byte 0  │ Byte 1  │ Byte 2    │ Byte 3...    │
├─────────┼─────────┼───────────┼──────────────┤
│ 0x7E    │ Command │ Parameter │ Data (opt)   │
│(Preamble)│         │           │              │
└─────────┴─────────┴───────────┴──────────────┘
```

**Field Descriptions**:
- **Preamble** (0x7E): Fixed sync byte to identify valid packets
- **Command**: Operation to perform (see command list below)
- **Parameter**: Specifies which parameter or data type
- **Data**: Optional payload (variable length depending on command)

---

### Command Types

#### 0x01 - READ_PARAM

**Purpose**: Read a telemetry parameter from TTC

**Request Format**:
```
[0x7E][0x01][PARAM_ID]
```

**Response Format**:
```
[DATA] (1, 2, or 4 bytes depending on parameter)
```

**Example**: Read voltage
```
Request:  7E 01 06          (Read PARAM_VOLTAGE)
Response: 0C E4             (3300 in hex = 3.3V in mV)
```

---

#### 0x02 - WRITE_PARAM

**Purpose**: Write a configuration parameter to TTC

**Request Format**:
```
[0x7E][0x02][PARAM_ID][DATA]
```

**Response Format**:
```
[0x00] (ACK) or [0xFF] (NACK)
```

**Example**: Enable transmitter
```
Request:  7E 02 0E 01       (Write PARAM_TX_ENABLE = 1)
Response: 00                (ACK)
```

---

#### 0x03 - TRANSMIT_PACKET

**Purpose**: Queue a packet for RF transmission to ground station

**Request Format**:
```
[0x7E][0x03][SIZE_LOW][SIZE_HIGH][PACKET_DATA...]
```

**Response Format**:
```
[0x00] (ACK) or [0xFF] (NACK if buffer full)
```

**Process**:
1. OBDH sends packet with size (little-endian)
2. TTC calls `downlink_add_packet()`
3. Packet queued in `down_buf` FIFO
4. Downlink manager task transmits when ready

**Example**: Transmit 10-byte packet
```
Request:  7E 03 0A 00 01 02 03 04 05 06 07 08 09 0A
          (Preamble, Command, Size=10, 10 bytes of data)
Response: 00 (ACK)
```

**Maximum Packet Size**: 230 bytes

---

#### 0x04 - READ_FIRST_PACKET

**Purpose**: Retrieve oldest received packet from uplink buffer

**Request Format**:
```
[0x7E][0x04]
```

**Response Format**:
```
[SIZE_LOW][SIZE_HIGH][PACKET_DATA...]
```

or if buffer empty:
```
[0x00][0x00]
```

**Process**:
1. OBDH requests packet
2. TTC calls `uplink_pop_packet()`
3. If packet available, returns size + data
4. If buffer empty, returns size=0

**Example**: Read received packet
```
Request:  7E 04
Response: 0F 00 48 65 6C 6C 6F ...
          (Size=15, "Hello..." data)
```

---

### Parameter List

#### System Information Parameters

| ID | Name | Size | Type | Description |
|----|------|------|------|-------------|
| 0x00 | PARAM_HW_VERSION | 1 byte | uint8 | Hardware version |
| 0x01 | PARAM_FW_VERSION | 4 bytes | uint32 | Firmware version |
| 0x02 | PARAM_DEVICE_ID | 2 bytes | uint16 | Device ID (0xCC2A/0xCC2B) |
| 0x03 | PARAM_RESET_CAUSE | 1 byte | uint8 | Last reset cause code |
| 0x04 | PARAM_RESET_COUNTER | 2 bytes | uint16 | Total reset count |
| 0x05 | PARAM_TIMESTAMP | 4 bytes | uint32 | System uptime (ms) |

#### Telemetry Parameters

| ID | Name | Size | Type | Description |
|----|------|------|------|-------------|
| 0x06 | PARAM_VOLTAGE | 2 bytes | uint16 | Input voltage (mV) |
| 0x07 | PARAM_CURRENT | 2 bytes | uint16 | Input current (mA) |
| 0x08 | PARAM_POWER | 2 bytes | uint16 | Input power (mW) |
| 0x09 | PARAM_TEMPERATURE | 2 bytes | uint16 | Temperature (Kelvin) |

#### Radio Parameters

| ID | Name | Size | Type | Description |
|----|------|------|------|-------------|
| 0x0A | PARAM_RADIO_RSSI | 2 bytes | int16 | Last RSSI (dBm) |
| 0x0B | PARAM_RADIO_TEMP | 2 bytes | uint16 | Radio temp (Kelvin) |
| 0x0C | PARAM_UPLINK_COUNT | 2 bytes | uint16 | Uplink packet count |
| 0x0D | PARAM_DOWNLINK_COUNT | 2 bytes | uint16 | Downlink packet count |

#### Configuration Parameters

| ID | Name | Size | Type | Description |
|----|------|------|------|-------------|
| 0x0E | PARAM_TX_ENABLE | 1 byte | bool | Enable/disable transmitter |
| 0x0F | PARAM_BEACON_INTERVAL | 2 bytes | uint16 | Beacon period (seconds) |

#### Buffer Status Parameters

| ID | Name | Size | Type | Description |
|----|------|------|------|-------------|
| 0x10 | PARAM_DOWNLINK_BUF_COUNT | 1 byte | uint8 | Packets in downlink buffer |
| 0x11 | PARAM_UPLINK_BUF_COUNT | 1 byte | uint8 | Packets in uplink buffer |

**Note**: Exact parameter IDs should be verified in `firmware/system/cmdpr.h`

---

### Protocol Implementation

#### OBDH Server Task Processing

```c
void task_obdh_server(void *pvParameters) {
    uint8_t cmd_buffer[7];
    uint8_t response[256];

    while(1) {
        // Wait for SPI data from OBDH
        if (spi_slave_read_available()) {
            // Read command (7 bytes default)
            spi_slave_dma_read(cmd_buffer, 7);

            // Verify preamble
            if (cmd_buffer[0] == 0x7E) {
                uint8_t cmd = cmd_buffer[1];
                uint8_t param = cmd_buffer[2];

                switch(cmd) {
                    case 0x01:  // READ_PARAM
                        obdh_read_param(param, response);
                        spi_slave_dma_write(response, param_size);
                        break;

                    case 0x02:  // WRITE_PARAM
                        obdh_write_param(param, &cmd_buffer[3]);
                        response[0] = 0x00;  // ACK
                        spi_slave_dma_write(response, 1);
                        break;

                    case 0x03:  // TRANSMIT_PACKET
                        // Change DMA size for packet reception
                        uint16_t size = cmd_buffer[3] | (cmd_buffer[4] << 8);
                        spi_slave_dma_change_transfer_size(size + 5);

                        // Wait for full packet
                        while(!spi_slave_read_available());
                        spi_slave_dma_read(cmd_buffer, size + 5);

                        // Add to downlink buffer
                        if (downlink_add_packet(&cmd_buffer[5], size) == 0) {
                            response[0] = 0x00;  // ACK
                        } else {
                            response[0] = 0xFF;  // NACK
                        }
                        spi_slave_dma_write(response, 1);

                        // Restore default DMA size
                        spi_slave_dma_change_transfer_size(7);
                        break;

                    case 0x04:  // READ_FIRST_PACKET
                        uint8_t packet[230];
                        uint16_t packet_size;

                        taskENTER_CRITICAL();
                        int result = uplink_pop_packet(packet, &packet_size);
                        taskEXIT_CRITICAL();

                        if (result == 0) {
                            // Packet available
                            response[0] = packet_size & 0xFF;
                            response[1] = (packet_size >> 8) & 0xFF;
                            memcpy(&response[2], packet, packet_size);
                            spi_slave_dma_write(response, packet_size + 2);
                        } else {
                            // No packet
                            response[0] = 0x00;
                            response[1] = 0x00;
                            spi_slave_dma_write(response, 2);
                        }
                        break;
                }
            }
        }

        vTaskDelay(pdMS_TO_TICKS(100));
    }
}
```

---

### Dynamic DMA Transfer Sizing

The SPI slave uses DMA for efficient transfers. For variable-length packets, the transfer size must be adjusted dynamically:

**Default Size**: 7 bytes (preamble + command + parameter + 4 data bytes)

**For Large Packets**:
```c
// Increase DMA size for packet reception
spi_slave_dma_change_transfer_size(packet_size + 5);

// Wait for transfer
while(!spi_slave_read_available());

// Read packet
spi_slave_dma_read(buffer, packet_size + 5);

// Restore default size
spi_slave_dma_change_transfer_size(7);
```

---

### Error Handling

#### Invalid Preamble

```c
if (cmd_buffer[0] != 0x7E) {
    // Ignore packet - likely desynchronized
    continue;
}
```

#### Unknown Command

```c
default:
    response[0] = 0xFF;  // NACK
    spi_slave_dma_write(response, 1);
    break;
```

#### Buffer Overflow

```c
if (downlink_add_packet(packet, size) != 0) {
    // Buffer full - return NACK
    response[0] = 0xFF;
}
```

---

## NGHam Protocol (Next Generation Ham)

Location: `firmware/app/libs/ngham-1.0/`

### Purpose

NGHam is an error-correcting code (ECC) protocol designed for amateur radio satellite communication. It provides robust data transmission over noisy RF channels.

### Features

- **Forward Error Correction (FEC)**: Reed-Solomon coding
- **Small packet overhead**: Efficient for short messages
- **Interleaving**: Protects against burst errors
- **CRC**: Additional error detection

### Encoding (Downlink)

```c
uint8_t payload[100] = { /* data */ };
uint8_t encoded[256];

// Encode with NGHam
ngham_encode(payload, 100, encoded);

// Get encoded size
uint16_t encoded_size = ngham_get_encoded_size(100);

// Transmit (skip first 8 bytes - preamble/sync handled by radio)
radio_send(&encoded[8], encoded_size - 8);
```

**Process**:
1. Input payload
2. Add Reed-Solomon parity bytes
3. Interleave data
4. Add preamble and sync word
5. Output encoded packet

**Overhead**: Approximately 20-30% depending on payload size

---

### Decoding (Uplink)

```c
uint8_t received[256];
uint8_t decoded[230];
uint16_t decoded_size;

// Receive from radio
int rx_len = radio_recv(received, 256);

// Decode NGHam packet
int result = ngham_decode(received, rx_len, decoded, &decoded_size);

if (result == 0) {
    // Success - add to uplink buffer
    uplink_add_packet(decoded, decoded_size);
} else {
    // Decoding failed - packet corrupted beyond recovery
    ttc_data_buf.radio.error_count++;
}
```

**Process**:
1. Input received data
2. Verify preamble/sync
3. De-interleave
4. Apply Reed-Solomon error correction
5. Verify CRC
6. Output decoded payload

---

### Error Correction Capability

**Reed-Solomon RS(255, 223)**:
- Can correct up to 16 byte errors
- Can detect up to 32 byte errors

**Typical Performance**:
- BER (Bit Error Rate) 10^-3 → PER (Packet Error Rate) < 10^-6
- Suitable for weak signal conditions (RSSI down to -120 dBm)

---

### Packet Structure

```
┌──────────┬──────────┬─────────────────┬──────────┬──────┐
│ Preamble │ Sync Word│ Payload (coded) │ Parity   │ CRC  │
│ (4 bytes)│ (4 bytes)│ (variable)      │ (32 bytes)│(2 B) │
└──────────┴──────────┴─────────────────┴──────────┴──────┘
    └──────┬─────────┘
      Removed before
      transmission
```

**Note**: First 8 bytes (preamble + sync) are typically removed before transmission because the radio IC adds its own preamble.

---

### Integration with Radio Driver

#### Transmit Flow

```
Payload (100 bytes)
    ↓
ngham_encode() → Encoded (142 bytes)
    ↓
Remove first 8 bytes → (134 bytes)
    ↓
radio_send() → Si446x adds preamble/sync
    ↓
RF transmission (142 bytes total)
```

#### Receive Flow

```
RF reception
    ↓
Si446x removes preamble/sync
    ↓
radio_recv() → Received data (134 bytes)
    ↓
ngham_decode() → Decoded payload (100 bytes)
    ↓
uplink_add_packet()
```

---

## Protocol Interaction Diagram

### Complete Communication Flow

```
┌────────────────┐                                    ┌─────────────────┐
│ Ground Station │                                    │ Satellite OBDH  │
└────────┬───────┘                                    └────────┬────────┘
         │                                                     │
         │ RF Signal (NGHam encoded)                          │
         ├─────────────────────────────────────►              │
         │                                      │              │
         │                              ┌───────▼───────┐     │
         │                              │  Si446x Radio │     │
         │                              │  (Decode RF)  │     │
         │                              └───────┬───────┘     │
         │                                      │              │
         │                              ┌───────▼───────┐     │
         │                              │ Uplink Task   │     │
         │                              │ (NGHam decode)│     │
         │                              └───────┬───────┘     │
         │                                      │              │
         │                              ┌───────▼───────┐     │
         │                              │ uplink_add_   │     │
         │                              │ packet()      │     │
         │                              └───────┬───────┘     │
         │                                      │              │
         │                              ┌───────▼───────┐     │
         │                              │ OBDH Server   │     │
         │                              │ (CMDPR)       │     │
         │                              └───────┬───────┘     │
         │                                      │              │
         │                                      │ SPI (CMDPR) │
         │                                      ├─────────────►│
         │                                      │              │
         │                                      │ READ_PACKET │
         │                                      │◄─────────────┤
         │                                      │              │
         │                                      │ Packet Data │
         │                                      ├─────────────►│
         │                                      │              │
         │                                      │              │
         │                                      │ TRANSMIT_PKT│
         │                                      │◄─────────────┤
         │                                      │              │
         │                              ┌───────▼───────┐     │
         │                              │ downlink_add_ │     │
         │                              │ packet()      │     │
         │                              └───────┬───────┘     │
         │                                      │              │
         │                              ┌───────▼───────┐     │
         │                              │ Downlink Task │     │
         │                              │ (NGHam encode)│     │
         │                              └───────┬───────┘     │
         │                                      │              │
         │                              ┌───────▼───────┐     │
         │                              │  Si446x Radio │     │
         │                              │  (Encode RF)  │     │
         │                              └───────┬───────┘     │
         │                                      │              │
         │ RF Signal (NGHam encoded)            │              │
         │◄─────────────────────────────────────┤              │
         │                                                     │
```

---

## Timing Considerations

### CMDPR Protocol Timing

**SPI Clock Speed**: Controlled by OBDH master (typically 1-4 MHz)

**DMA Transfer Time**:
- 7 bytes @ 1 MHz SPI: ~56 µs
- 230 bytes @ 1 MHz SPI: ~1.84 ms

**OBDH Poll Period**: 100 ms (task period)

**Latency**:
- OBDH request to TTC response: <200 µs (DMA-based)
- End-to-end (OBDH→TTC→OBDH): <100 ms (limited by task period)

---

### NGHam Protocol Timing

**Encoding Time**: ~10 ms (100-byte payload on MSP430 @ 32 MHz)

**Decoding Time**: ~15 ms (includes error correction)

**RF Transmission Time** (depends on baud rate):
- @ 1200 bps: 230 bytes = 1.53 seconds
- @ 9600 bps: 230 bytes = 192 ms
- @ 19200 bps: 230 bytes = 96 ms

---

## Security Considerations

### Current Implementation

**No Encryption**: Data transmitted in plaintext

**No Authentication**: No verification of packet origin

**Risks**:
- Eavesdropping (anyone can receive packets)
- Spoofing (fake commands could be injected)

### Recommendations for Future Versions

1. **AES Encryption**: Encrypt payload before NGHam encoding
2. **HMAC**: Authenticate packets with shared secret
3. **Sequence Numbers**: Prevent replay attacks
4. **Command Whitelisting**: Only accept specific command IDs

**Example Encrypted Flow**:
```
Payload → AES Encrypt → NGHam Encode → Transmit
```

---

## Performance Optimization

### CMDPR Optimization

**Current**: 100 ms polling period
- Latency: 0-100 ms
- CPU usage: ~5%

**Optimization**: Interrupt-driven
- Latency: <1 ms
- CPU usage: <1%
- Implementation: Use SPI slave interrupt instead of polling

---

### NGHam Optimization

**Current**: Software Reed-Solomon
- Encoding: ~10 ms
- Decoding: ~15 ms

**Optimization**: Hardware accelerator (future)
- Encoding: <1 ms
- Decoding: <2 ms
- Requires MCU with crypto engine

---

## Troubleshooting

### CMDPR Issues

**Problem**: OBDH not receiving responses

**Debug Steps**:
1. Verify preamble (0x7E) in OBDH transmission
2. Check SPI clock polarity/phase match
3. Measure DMA transfer timing with scope
4. Enable sys_log debugging in OBDH task

**Problem**: Corrupted parameter data

**Causes**:
- Endianness mismatch (little-endian expected)
- DMA buffer overrun
- SPI timing issues

---

### NGHam Issues

**Problem**: High packet error rate

**Debug Steps**:
1. Check RSSI (should be > -110 dBm for reliable decoding)
2. Verify radio configuration (modulation, baud rate)
3. Test with known-good packets
4. Monitor error counter in telemetry

**Problem**: All packets fail decoding

**Causes**:
- Sync word mismatch
- Wrong NGHam parameters
- Radio not receiving data

---

## Related Documentation

- [Datapath Documentation](01-datapath.md)
- [Interface Documentation](02-interfaces.md)
- [Task Architecture](03-tasks.md)

---

## References

### NGHam Protocol

- GitHub: [https://github.com/skagmo/ngham](https://github.com/skagmo/ngham)
- Designed for amateur satellite communication
- Based on Reed-Solomon FEC

### CMDPR Protocol

- Custom protocol designed for TTC-OBDH communication
- Inspired by MAVLink and other embedded protocols
- Optimized for low-latency SPI transfers

---

## Appendix: Example Transactions

### Example 1: Read Temperature

**OBDH Request**:
```
7E 01 09           // READ_PARAM, PARAM_TEMPERATURE
```

**TTC Response**:
```
15 01              // 0x0115 = 277 Kelvin = 4°C
```

---

### Example 2: Transmit Beacon Packet

**OBDH Request**:
```
7E 03 0E 00        // TRANSMIT_PACKET, Size=14 bytes
42 45 41 43 4F 4E 20 54 45 53 54 21 21 21
// "BEACON TEST!!!"
```

**TTC Response**:
```
00                 // ACK
```

**Result**: Packet queued in downlink buffer, transmitted by Downlink Manager task

---

### Example 3: Retrieve Received Packet

**OBDH Request**:
```
7E 04              // READ_FIRST_PACKET
```

**TTC Response** (if packet available):
```
10 00              // Size = 16 bytes
48 45 4C 4C 4F 20 46 52 4F 4D 20 47 52 4F 55 4E 44
// "HELLO FROM GROUND"
```

**TTC Response** (if buffer empty):
```
00 00              // Size = 0
```
