# TTC 2.0 Firmware Datapath Documentation

## Overview

The TTC 2.0 firmware implements a robust datapath for routing telemetry and telecommand packets between the satellite's OBDH (On-Board Data Handling) computer and ground station via RF links. This document describes the data structures, buffer management, and packet flow.

## Core Data Structure

### Main Telemetry Structure (`ttc_data_t`)

Location: `firmware/app/structs/ttc_data.h`

```c
typedef struct {
    uint32_t timestamp;                  // System ticks (milliseconds)
    uint16_t temperature;                // Microcontroller temperature (Kelvin)
    uint16_t voltage;                    // Input voltage (millivolts)
    uint16_t current;                    // Input current (milliamperes)
    uint16_t power;                      // Input power (milliwatts)
    uint8_t last_reset_cause;            // Reset cause code
    uint16_t reset_counter;              // System reset counter
    uint8_t hw_version;                  // Hardware version identifier
    uint32_t fw_version;                 // Firmware version
    uint16_t device_id;                  // Device ID (0xCC2A or 0xCC2B)
    radio_data_t radio;                  // Radio telemetry data
    antenna_telemetry_t antenna;         // Antenna telemetry
    transmission_buf_t down_buf;         // Downlink FIFO buffer
    transmission_buf_t up_buf;           // Uplink FIFO buffer
} ttc_data_t;
```

**Global Instance**: `ttc_data_t ttc_data_buf` - Shared across all FreeRTOS tasks

---

## Transmission Buffer Architecture

### Circular FIFO Buffer (`transmission_buf_t`)

The firmware implements two circular FIFO buffers for packet queuing:
- **Downlink Buffer**: Stores packets from OBDH to be transmitted to ground
- **Uplink Buffer**: Stores received packets from ground to be read by OBDH

```c
typedef struct {
    uint8_t packet_array[5][230];        // 5 packet slots, 230 bytes each
    uint16_t packet_sizes[5];            // Size of each packet (in bytes)
    uint8_t position_to_write;           // Write pointer (0-4)
    uint8_t position_to_read;            // Read pointer (0-4)
} transmission_buf_t;
```

### Buffer Characteristics

- **Capacity**: 5 packets maximum
- **Packet Size**: Up to 230 bytes per packet
- **Total Memory**: 1150 bytes per buffer (2300 bytes total)
- **Overflow Behavior**: Circular wrapping (oldest packet overwritten)

---

## Datapath Operations

### Downlink Operations

Location: `firmware/app/structs/ttc_data.c`

#### Adding Packets to Downlink Queue

```c
int downlink_add_packet(uint8_t *packet, uint16_t packet_size);
```

**Function**: Adds a packet to the downlink transmission buffer

**Parameters**:
- `packet`: Pointer to packet data
- `packet_size`: Size of packet (max 230 bytes)

**Returns**:
- `0`: Success
- `-1`: Invalid packet size (>230 bytes)

**Process**:
1. Validate packet size
2. Copy packet to `packet_array[position_to_write]`
3. Store size in `packet_sizes[position_to_write]`
4. Increment write pointer (wraps at 5)

**Usage Example**:
```c
uint8_t data[50] = {0x01, 0x02, ...};
downlink_add_packet(data, 50);
```

#### Retrieving Packets from Downlink Queue

```c
int downlink_pop_packet(uint8_t *output_packet, uint16_t *packet_size);
```

**Function**: Retrieves the oldest packet from downlink buffer

**Parameters**:
- `output_packet`: Buffer to store retrieved packet
- `packet_size`: Pointer to store packet size

**Returns**:
- `0`: Success
- `-1`: Buffer empty

**Process**:
1. Check if buffer is empty (`position_to_read == position_to_write`)
2. Copy packet from `packet_array[position_to_read]` to output
3. Copy size from `packet_sizes[position_to_read]`
4. Increment read pointer (wraps at 5)

---

### Uplink Operations

#### Adding Packets to Uplink Queue

```c
int uplink_add_packet(uint8_t *packet, uint16_t packet_size);
```

**Function**: Adds a received packet to the uplink buffer

**Parameters**:
- `packet`: Pointer to received packet data
- `packet_size`: Size of packet (max 230 bytes)

**Returns**:
- `0`: Success
- `-1`: Invalid packet size

**Process**: Identical to downlink_add_packet but operates on `up_buf`

#### Retrieving Packets from Uplink Queue

```c
int uplink_pop_packet(uint8_t *output_packet, uint16_t *packet_size);
```

**Function**: Retrieves the oldest received packet from uplink buffer

**Parameters**:
- `output_packet`: Buffer to store retrieved packet
- `packet_size`: Pointer to store packet size

**Returns**:
- `0`: Success
- `-1`: Buffer empty

**Process**: Identical to downlink_pop_packet but operates on `up_buf`

---

## Data Flow Paths

### Uplink Datapath (Ground → Satellite)

```
┌──────────────────┐
│   RF Signal      │
│  (VHF/UHF Band)  │
└────────┬─────────┘
         │
         v
┌──────────────────────────────┐
│   Si446x Radio IC            │
│   (SPI Interface)            │
└────────┬─────────────────────┘
         │
         v
┌──────────────────────────────┐
│   Radio Device Driver        │
│   firmware/devices/radio/    │
└────────┬─────────────────────┘
         │
         v
┌──────────────────────────────┐
│   Uplink Manager Task        │
│   (300ms period, Priority 3) │
│   - Polls radio_available()  │
│   - Calls radio_recv()       │
└────────┬─────────────────────┘
         │
         v
┌──────────────────────────────┐
│   NGHam Decoder              │
│   (Error Correction)         │
└────────┬─────────────────────┘
         │
         v
┌──────────────────────────────┐
│   uplink_add_packet()        │
│   → up_buf FIFO              │
└────────┬─────────────────────┘
         │
         v
┌──────────────────────────────┐
│   OBDH Server Task           │
│   (100ms period, Priority 5) │
│   - Processes READ_PACKET    │
│   - Calls uplink_pop_packet()│
└────────┬─────────────────────┘
         │
         v
┌──────────────────────────────┐
│   SPI Slave Interface        │
│   (DMA Transfer)             │
└────────┬─────────────────────┘
         │
         v
┌──────────────────────────────┐
│   Satellite OBDH Computer    │
└──────────────────────────────┘
```

---

### Downlink Datapath (Satellite → Ground)

```
┌──────────────────────────────┐
│   Satellite OBDH Computer    │
└────────┬─────────────────────┘
         │
         v
┌──────────────────────────────┐
│   SPI Slave Interface        │
│   (DMA Transfer)             │
└────────┬─────────────────────┘
         │
         v
┌──────────────────────────────┐
│   OBDH Server Task           │
│   (100ms period, Priority 5) │
│   - Processes TRANSMIT_PACKET│
└────────┬─────────────────────┘
         │
         v
┌──────────────────────────────┐
│   downlink_add_packet()      │
│   → down_buf FIFO            │
└────────┬─────────────────────┘
         │
         v
┌──────────────────────────────┐
│   Downlink Manager Task      │
│   (150ms period, Priority 3) │
│   - Calls downlink_pop_packet│
└────────┬─────────────────────┘
         │
         v
┌──────────────────────────────┐
│   NGHam Encoder              │
│   (Add Error Correction)     │
└────────┬─────────────────────┘
         │
         v
┌──────────────────────────────┐
│   Radio Device Driver        │
│   firmware/devices/radio/    │
│   - Calls radio_send()       │
└────────┬─────────────────────┘
         │
         v
┌──────────────────────────────┐
│   Si446x Radio IC            │
│   (SPI Interface)            │
└────────┬─────────────────────┘
         │
         v
┌──────────────────────────────┐
│   RF Signal Transmission     │
│   (VHF/UHF Band)             │
└──────────────────────────────┘
```

---

## Packet Format and Processing

### NGHam Protocol Integration

Location: `firmware/app/libs/ngham-1.0/`

The NGHam (Next Generation Ham) protocol adds forward error correction to packets:

**Encoding** (Downlink):
```c
ngham_encode(input_packet, packet_size, encoded_packet);
// First 8 bytes (preamble/sync) removed before transmission
// Actual transmission starts at encoded_packet[8]
```

**Decoding** (Uplink):
```c
ngham_decode(received_data, received_size, decoded_packet, &decoded_size);
// Returns error-corrected payload
```

**Benefits**:
- Error detection and correction
- Improved link reliability
- Reed-Solomon encoding

---

## Buffer Management Best Practices

### Thread Safety

**Critical Sections**: The OBDH server task uses FreeRTOS critical sections when accessing shared data:

```c
taskENTER_CRITICAL();
uplink_pop_packet(packet_buffer, &size);
taskEXIT_CRITICAL();
```

### Buffer Monitoring

The CMDPR protocol provides parameters to monitor buffer status:
- **PARAM_LAST_DOWNLINK_PACKET_COUNT**: Number of packets sent
- **PARAM_LAST_UPLINK_PACKET_COUNT**: Number of packets received

### Overflow Handling

**Current Implementation**: Circular buffer overwrites oldest packet
**Recommendation**: Monitor write/read pointer delta to detect overflows

```c
uint8_t packets_in_buffer = (write_pos - read_pos + 5) % 5;
if (packets_in_buffer >= 4) {
    // Buffer nearly full - log warning
}
```

---

## Performance Characteristics

### Latency

**Uplink Latency** (Ground → OBDH):
- Radio reception: ~0-300ms (task period)
- NGHam decoding: <10ms
- FIFO buffering: <1ms
- OBDH poll: ~0-100ms (task period)
- **Total**: 0-410ms typical

**Downlink Latency** (OBDH → Ground):
- FIFO buffering: <1ms
- Downlink manager poll: ~0-150ms (task period)
- NGHam encoding: <10ms
- Radio transmission: 100-500ms (depends on packet size and baud rate)
- **Total**: 100-660ms typical

### Throughput

**Maximum Packet Rate**:
- Downlink: ~6.67 packets/sec (limited by 150ms task period)
- Uplink: ~3.33 packets/sec (limited by 300ms task period)

**Maximum Data Rate** (230 bytes/packet):
- Downlink: ~1.5 KB/sec
- Uplink: ~0.77 KB/sec

**Note**: Actual RF throughput depends on radio configuration (modulation, baud rate, etc.)

---

## Configuration and Customization

### Buffer Size Modification

To change buffer capacity, edit `firmware/app/structs/ttc_data.h`:

```c
// Increase from 5 to 10 packets
typedef struct {
    uint8_t packet_array[10][230];  // Changed from 5 to 10
    uint16_t packet_sizes[10];      // Changed from 5 to 10
    uint8_t position_to_write;
    uint8_t position_to_read;
} transmission_buf_t;
```

**Memory Impact**: +1150 bytes per buffer (2300 bytes total)

### Maximum Packet Size

To change maximum packet size, modify:

```c
// Increase from 230 to 512 bytes
uint8_t packet_array[5][512];  // Changed from 230
uint16_t packet_sizes[5];
```

**Considerations**:
- Ensure NGHam encoder buffer is large enough
- Verify radio driver supports larger packets
- Check memory constraints (MSP430 has limited RAM)

---

## Related Files

- `firmware/app/structs/ttc_data.h` - Data structure definitions
- `firmware/app/structs/ttc_data.c` - Buffer management functions
- `firmware/app/tasks/uplink.c` - Uplink manager task
- `firmware/app/tasks/downlink.c` - Downlink manager task
- `firmware/app/tasks/obdh.c` - OBDH server task
- `firmware/app/libs/ngham-1.0/` - NGHam protocol library
- `firmware/devices/radio/` - Radio device abstraction

---

## Troubleshooting

### Symptoms: Packets Not Received

**Possible Causes**:
1. Buffer overflow (write pointer caught up to read pointer)
2. NGHam decoding failure (corrupted RF signal)
3. OBDH not polling frequently enough

**Debug Steps**:
1. Monitor packet count telemetry
2. Check radio RSSI values
3. Enable sys_log debugging in uplink task

### Symptoms: Packets Not Transmitted

**Possible Causes**:
1. Radio in wrong state (not initialized)
2. Downlink buffer empty
3. Radio mutex locked by another task

**Debug Steps**:
1. Verify radio_init() completed successfully
2. Check downlink packet count
3. Monitor radio task synchronization

---

## Future Improvements

1. **Priority Queuing**: Implement separate queues for high-priority telecommands
2. **Buffer Statistics**: Add telemetry for buffer fullness, overflow events
3. **Adaptive Rate Control**: Adjust task periods based on buffer occupancy
4. **Packet Timestamping**: Add timestamp field to track end-to-end latency
5. **CRC Validation**: Add additional checksum validation before/after NGHam
