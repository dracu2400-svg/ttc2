# TTC2 Firmware Interface Specifications

## Overview

This document provides detailed specifications for all communication interfaces used in the TTC2 firmware, including SPI, I2C, UART, and custom protocols.

## Table of Contents

1. [SPI Interfaces](#spi-interfaces)
2. [I2C Interfaces](#i2c-interfaces)
3. [UART Interfaces](#uart-interfaces)
4. [Protocol Specifications](#protocol-specifications)
5. [Device-Specific Interfaces](#device-specific-interfaces)

---

## SPI Interfaces

The TTC2 firmware implements 6 SPI master ports and 1 SPI slave interface using the MSP430's eUSCI modules.

### SPI Master Configuration

#### General SPI Master Settings

```c
// SPI Configuration Structure
typedef struct {
    spi_port_t port;          // SPI port number (0-5)
    uint32_t clock_speed_hz;  // Clock frequency in Hz
    spi_mode_t mode;          // SPI mode (0-3)
    spi_bit_order_t bit_order;// MSB or LSB first
} spi_config_t;
```

**SPI Modes:**
- **Mode 0**: CPOL=0, CPHA=0 (Clock idle low, sample on rising edge)
- **Mode 1**: CPOL=0, CPHA=1 (Clock idle low, sample on falling edge)
- **Mode 2**: CPOL=1, CPHA=0 (Clock idle high, sample on falling edge)
- **Mode 3**: CPOL=1, CPHA=1 (Clock idle high, sample on rising edge)

**Bit Order:**
- **MSB First**: Most significant bit transmitted first (default for most devices)
- **LSB First**: Least significant bit transmitted first

#### SPI PORT 0 (eUSCI_A0)

**Physical Pins:**
- CLK: P2.0 (GPIO_PIN_8)
- MOSI: P2.4 (GPIO_PIN_12)
- MISO: P2.5 (GPIO_PIN_13)

**Configuration:**
```c
SPI_PORT_0
Clock Speed: 1 MHz (CONFIG_SPI_PORT_0_SPEED_BPS = 1000000UL)
Mode: Configurable
Master Clock Source: SMCLK (32 MHz)
```

**Usage:**
- General purpose SPI
- Available for external devices

**Driver Functions:**
```c
int spi_init(spi_port_t port, spi_config_t config);
int spi_write(spi_port_t port, uint8_t *data, uint16_t len);
int spi_read(spi_port_t port, uint8_t *data, uint16_t len);
int spi_transfer(spi_port_t port, uint8_t *tx_data, uint8_t *rx_data, uint16_t len);
int spi_select_slave(spi_port_t port, spi_cs_t cs, bool active);
```

#### SPI PORT 3 (eUSCI_A1) - Radio Interface

**Physical Pins:**
- CLK: P2.1 (GPIO_PIN_9)
- MOSI: P2.2 (GPIO_PIN_10)
- MISO: P2.3 (GPIO_PIN_11)
- CS: P2.0 (GPIO_PIN_8)

**Configuration:**
```c
SPI_PORT_3
Connected Device: Si446x or SX127x Radio Transceiver
Clock Speed: Varies by radio IC (typically 1-10 MHz)
Mode: Depends on radio IC
    - Si446x: Mode 0 or 1
    - SX127x: Mode 1
Chip Select: Active LOW, GPIO_PIN_8
```

**Additional Control Pins (SX127x):**
- RESET: P3.0 (GPIO_PIN_16)
- nIRQ: P3.1 (GPIO_PIN_17)

**Si446x Specific Operations:**
```c
// Initialize Si446x radio via SPI
int si446x_init(void);

// Send command to Si446x
int si446x_cmd(uint8_t cmd, uint8_t *params, uint8_t param_len);

// Wait for Clear To Send (CTS) response
int si446x_wait_cts(void);

// Transmit long packet
int si446x_tx_long_packet(uint8_t *data, uint16_t len);

// Receive packet
int si446x_receive(uint8_t *data, uint16_t len);

// FIFO access
int si446x_fifo_write(uint8_t *data, uint16_t len);
int si446x_fifo_read(uint8_t *data, uint16_t len);

// Property access
int si446x_set_property(uint8_t group, uint8_t num_props,
                         uint8_t start_prop, uint8_t *data);
int si446x_get_property(uint8_t group, uint8_t num_props,
                         uint8_t start_prop, uint8_t *data);
```

**Timing Requirements:**
- CTS Timeout: 2500 µs (typical: 20 µs)
- TX Timeout: 20000 ms (depends on packet size and data rate)
- SPI Clock: Must be stable and within radio IC specifications

**Mutex Protection:**
```c
// Si446x uses mutex for thread-safe access
static QueueHandle_t si446x_mutex;

int si446x_mutex_take(void);  // Timeout: 100 ms
int si446x_mutex_give(void);
```

#### SPI Slave Interface - OBDH Communication

**Physical Pins:**
- CLK: Shared with SPI PORT 2 (P9.1, GPIO_PIN_61)
- MOSI: Shared with SPI PORT 2 (P9.2, GPIO_PIN_62)
- MISO: Shared with SPI PORT 2 (P9.3, GPIO_PIN_63)
- CS: GPIO_PIN_66 (P9.2)
- EN: GPIO_PIN_69 (P9.9) - Enable signal
- RDY: GPIO_PIN_62 (P8.6) - Ready signal

**Configuration:**
```c
SPI Slave Mode (Passive Receiver)
Master: OBDH (External MCU)
Protocol: CMDPR (Command/Parameter)
Max Packet Size: 220 bytes
Mode: Determined by OBDH master
```

**Operation:**
1. OBDH asserts EN (Enable) signal
2. TTC asserts RDY (Ready) signal
3. OBDH initiates SPI transfer (as master)
4. TTC receives command in RX buffer (interrupt-driven)
5. OBDH Server task processes command
6. TTC prepares response in TX buffer
7. OBDH reads response via next SPI transfer

**Driver Functions:**
```c
int spi_slave_init(void);
int spi_slave_enable(void);
int spi_slave_disable(void);
int spi_slave_read(uint8_t *data, uint16_t len);
int spi_slave_write(uint8_t *data, uint16_t len);
```

**Interrupt Handling:**
```c
// RX interrupt fires when data received from master
void spi_slave_rx_isr(void);

// TX interrupt fires when master reads data
void spi_slave_tx_isr(void);
```

### SPI Best Practices

1. **Always check if port is initialized** before use
2. **Select slave before transaction**, deselect after
3. **Use appropriate SPI mode** for each device
4. **Respect timing requirements** (setup, hold, clock frequency)
5. **Use mutex for shared resources** (especially radio)
6. **Handle errors gracefully** (timeouts, CRC errors)

---

## I2C Interfaces

The TTC2 firmware implements 3 I2C master ports using the MSP430's eUSCI_B modules.

### I2C Master Configuration

#### General I2C Settings

```c
// I2C Configuration Structure
typedef struct {
    i2c_port_t port;          // I2C port number (0-2)
    uint32_t clock_speed_hz;  // Clock frequency (100kHz or 400kHz)
    i2c_mode_t mode;          // Master or Slave (only Master supported)
} i2c_config_t;
```

**Clock Speeds:**
- **Standard Mode**: 100 kHz
- **Fast Mode**: 400 kHz

**Timeout:**
- **Slave Timeout**: 10000 ms (10 seconds)

#### I2C PORT 0 (eUSCI_B0) - Power Sensors

**Configuration:**
```c
I2C_PORT_0
Connected Devices: INA220 / INA226 Power Sensors
Clock Speed: 100 kHz or 400 kHz (device dependent)
Slave Addresses: Configurable (typically 0x40-0x4F)
Purpose: Voltage, current, and power monitoring
```

**INA22x Operations:**
```c
// Initialize INA220/226 sensor
int ina22x_init(i2c_port_t port, uint8_t slave_addr);

// Configuration
int ina22x_set_config(uint8_t port, uint8_t addr, uint16_t config);

// Calibration (for current measurement)
int ina22x_set_calibration(uint8_t port, uint8_t addr, uint16_t cal_value);

// Read measurements
int ina22x_read_bus_voltage(uint8_t port, uint8_t addr, uint16_t *voltage_mv);
int ina22x_read_shunt_voltage(uint8_t port, uint8_t addr, int16_t *voltage_uv);
int ina22x_read_current(uint8_t port, uint8_t addr, int16_t *current_ma);
int ina22x_read_power(uint8_t port, uint8_t addr, uint16_t *power_mw);
```

**INA226 Registers:**
- 0x00: Configuration Register
- 0x01: Shunt Voltage Register
- 0x02: Bus Voltage Register
- 0x03: Power Register
- 0x04: Current Register
- 0x05: Calibration Register

**Measurement Ranges:**
- **Bus Voltage**: 0-36V (INA226), 0-26V (INA220)
- **Shunt Voltage**: ±81.92 mV
- **Resolution**: 16-bit
- **Conversion Time**: Configurable (140 µs to 8.244 ms)

#### I2C PORT 2 (eUSCI_B2) - ISIS Antenna

**Configuration:**
```c
I2C_PORT_2
Connected Devices: ISIS Antenna Deployment System
Clock Speed: 100 kHz (ISIS_ANTENNA_I2C_CLOCK_HZ)
Slave Address UC_A: 0x31
Slave Address UC_B: 0x32
Control Pins:
    EN (Enable): GPIO_PIN_69 (P9.9)
    RDY (Ready): GPIO_PIN_62 (P8.6)
```

**ISIS Antenna Operations:**
```c
// Initialize ISIS antenna controller
int isis_antenna_init(void);

// Deployment commands
int isis_antenna_arm(void);
int isis_antenna_disarm(void);
int isis_antenna_deploy(uint8_t antenna, uint8_t time_sec, bool override);
int isis_antenna_deploy_sequence(uint8_t time_sec);

// Status and telemetry
int isis_antenna_read_deployment_status(isis_antenna_status_t *status);
int isis_antenna_get_temperature(int16_t *temp_c);
int isis_antenna_get_uptime(uint32_t *uptime_sec);

// Reset
int isis_antenna_reset(void);
```

**ISIS Antenna Status Structure:**
```c
typedef struct {
    bool antenna_1_deployed;
    bool antenna_2_deployed;
    bool antenna_3_deployed;
    bool antenna_4_deployed;
    bool deployment_active;
    bool armed;
    uint8_t deployment_time_left;
} isis_antenna_status_t;
```

**Deployment Parameters:**
- **Antenna Elements**: 4 independent antennas
- **Burn Time**: 10 sec (independent) or 20 sec (sequential)
- **Max Attempts**: 10
- **Override**: Can force deployment even if already deployed

**I2C Transaction Format:**
```
Master → Slave: [START] [SLAVE_ADDR + W] [COMMAND] [PARAMS...] [STOP]
Master ← Slave: [START] [SLAVE_ADDR + R] [DATA...] [STOP]
```

#### I2C Driver Functions

```c
// Port initialization
int i2c_init(i2c_port_t port, i2c_config_t config);

// Data transfer
int i2c_write(i2c_port_t port, uint8_t slave_addr,
              uint8_t *data, uint16_t len);
int i2c_read(i2c_port_t port, uint8_t slave_addr,
             uint8_t *data, uint16_t len);
int i2c_write_read(i2c_port_t port, uint8_t slave_addr,
                   uint8_t *tx_data, uint16_t tx_len,
                   uint8_t *rx_data, uint16_t rx_len);

// Register access (common pattern)
int i2c_write_reg(i2c_port_t port, uint8_t slave_addr,
                  uint8_t reg, uint8_t value);
int i2c_read_reg(i2c_port_t port, uint8_t slave_addr,
                 uint8_t reg, uint8_t *value);
```

### I2C Best Practices

1. **Check for bus errors** after each transaction
2. **Implement timeouts** to prevent bus lockup
3. **Use repeated start** when switching from write to read
4. **Pull-up resistors**: Ensure proper I2C pull-ups (typically 4.7kΩ)
5. **Clock stretching**: Some slaves may stretch clock during processing
6. **Multi-master**: Current implementation is single-master only

---

## UART Interfaces

The TTC2 firmware implements 3 UART ports using the MSP430's eUSCI_A modules.

### UART Configuration

#### General UART Settings

```c
// UART Configuration Structure
typedef struct {
    uart_port_t port;          // UART port number (0-2)
    uint32_t baudrate;         // Baud rate in bps
    uart_data_bits_t data_bits;// 7 or 8 data bits
    uart_parity_t parity;      // None, Even, Odd
    uart_stop_bits_t stop_bits;// 1 or 2 stop bits
} uart_config_t;
```

**Supported Baud Rates:**
- 9600, 19200, 38400, 57600, 115200 bps (most common)
- Configurable up to 1 Mbps (hardware dependent)

**Data Format:**
- **Data Bits**: 7 or 8 bits
- **Parity**: None (default), Even, Odd
- **Stop Bits**: 1 (default) or 2

#### UART PORT 0 (eUSCI_A0) - Debug Console

**Configuration:**
```c
UART_PORT_0
Baudrate: 115200 bps
Data: 8 bits
Parity: None
Stop bits: 1
Purpose: System debug logging (sys_log output)
```

**Usage:**
```c
// Initialize UART for debug logging
uart_init(UART_PORT_0, 115200);

// sys_log automatically uses UART_PORT_0
sys_log_print_event_from_module(SYS_LOG_INFO, "MODULE", "Message");
sys_log_print_msg("String");
sys_log_print_uint(value);
sys_log_print_hex(value);
sys_log_new_line();
```

**Log Levels:**
```c
typedef enum {
    SYS_LOG_NONE = 0,
    SYS_LOG_ERROR,
    SYS_LOG_WARNING,
    SYS_LOG_INFO,
    SYS_LOG_DEBUG
} sys_log_level_t;
```

**Output Format:**
```
[LEVEL] MODULE: Message
```

Example:
```
[INFO] Radio: Initializing radio device...
[INFO] Radio: Transmitting 128 byte(s)...
[ERROR] SPI: Error during transfer!
```

#### UART Driver Functions

```c
// Port initialization
int uart_init(uart_port_t port, uint32_t baudrate);

// Data transmission
int uart_write(uart_port_t port, uint8_t *data, uint16_t len);
int uart_write_byte(uart_port_t port, uint8_t byte);

// Data reception
int uart_read(uart_port_t port, uint8_t *data, uint16_t len);
int uart_read_byte(uart_port_t port);

// Status
int uart_bytes_available(uart_port_t port);

// Interrupt-driven RX
void uart_rx_isr(uart_port_t port);
```

**RX Buffer:**
- Interrupt-driven reception
- Circular buffer implementation
- Buffer size: Configurable (typically 256 bytes)

### UART Best Practices

1. **Match baud rates** exactly between devices
2. **Use interrupt-driven RX** to prevent data loss
3. **Check buffer overflow** regularly
4. **Flush buffers** before critical operations
5. **Add timeout handling** for read operations
6. **Use flow control** if available (RTS/CTS)

---

## Protocol Specifications

### CMDPR Protocol (Command/Parameter)

The CMDPR protocol enables communication between the TTC module and the OBDH computer via SPI.

#### Packet Structure

```c
typedef struct {
    uint8_t command;           // Command ID (1 byte)
    uint8_t parameter;         // Parameter ID (1 byte)
    cmdpr_data_t data;         // Variable-length data
} cmdpr_package_t;
```

**Total Packet Size**: Up to 220 bytes (including command, parameter, and data)

#### Commands

| Command ID | Name | Direction | Description |
|------------|------|-----------|-------------|
| 0x01 | READ_PARAM | OBDH → TTC | Read a parameter value |
| 0x02 | WRITE_PARAM | OBDH → TTC | Write a parameter value |
| 0x03 | TRANSMIT_PACKET | OBDH → TTC | Queue packet for RF transmission |
| 0x04 | READ_FIRST_PACKET | OBDH → TTC | Retrieve oldest received RF packet |

#### Parameters (0-23)

**Device Information:**
- 0x00: Device ID (uint8_t)
- 0x01: Hardware Version (uint16_t)
- 0x02: Firmware Version (uint32_t)

**System Telemetry:**
- 0x03: System Time / Timestamp (uint32_t, seconds)
- 0x04: Temperature (uint16_t, °C × 100)
- 0x05: Voltage (uint16_t, mV)
- 0x06: Current (uint16_t, mA)
- 0x07: Power (uint16_t, mW)
- 0x08: Last Reset Cause (uint8_t)

**Radio Telemetry:**
- 0x09: TX Packet Counter (uint32_t)
- 0x0A: RX Packet Counter (uint32_t)
- 0x0B: Last RSSI (int16_t, dBm)
- 0x0C: Last Radio Error (uint8_t)
- 0x0D: Radio Temperature (uint16_t, °C × 100)

**Antenna Telemetry:**
- 0x0E: Antenna Status (uint8_t, bit field)
- 0x0F: Antenna Temperature (uint16_t, °C × 100)
- 0x10: Antenna Deployed Flags (uint8_t, bit field)

**Buffer Status:**
- 0x11: Downlink Buffer Read Position (uint8_t)
- 0x12: Downlink Buffer Write Position (uint8_t)
- 0x13: Uplink Buffer Read Position (uint8_t)
- 0x14: Uplink Buffer Write Position (uint8_t)

**Reserved:**
- 0x15-0x17: Reserved for future use

#### Command Examples

**READ_PARAM Example:**
```c
// OBDH reads system temperature
Request:
    command = 0x01 (READ_PARAM)
    parameter = 0x04 (Temperature)
    data = (none)

Response:
    command = 0x01
    parameter = 0x04
    data = 0x0BB8 (3000 → 30.00°C)
```

**WRITE_PARAM Example:**
```c
// OBDH sets system time
Request:
    command = 0x02 (WRITE_PARAM)
    parameter = 0x03 (System Time)
    data = 0x00015180 (86400 seconds = 1 day)

Response:
    command = 0x02
    parameter = 0x03
    data = 0x00 (Success)
```

**TRANSMIT_PACKET Example:**
```c
// OBDH queues packet for downlink
Request:
    command = 0x03 (TRANSMIT_PACKET)
    parameter = 0x00 (unused)
    data = [packet_length (1 byte)] [packet_data (up to 219 bytes)]

Response:
    command = 0x03
    parameter = 0x00
    data = 0x00 (Success) or 0xFF (Buffer full)
```

**READ_FIRST_PACKET Example:**
```c
// OBDH retrieves received uplink packet
Request:
    command = 0x04 (READ_FIRST_PACKET)
    parameter = 0x00 (unused)
    data = (none)

Response:
    command = 0x04
    parameter = 0x00
    data = [packet_length (1 byte)] [packet_data (up to 219 bytes)]
        or [0x00] if no packets available
```

### NGHAM Protocol (FEC Encoding)

NGHAM is an amateur radio packet format with forward error correction.

#### Features
- **Reed-Solomon Error Correction**: Corrects burst errors
- **CCSDS Scrambler**: Optimizes RF spectrum
- **CRC-CCITT Validation**: Detects transmission errors
- **Variable Packet Length**: Up to 255 bytes payload

#### Packet Structure

```
┌────────────┬──────────┬─────────────┬────────┐
│  Preamble  │   Sync   │   Payload   │  CRC   │
│  (8 bytes) │ (variable)│ (variable) │(2 bytes)│
└────────────┴──────────┴─────────────┴────────┘

Note: Preamble and Sync are removed before RF transmission
```

#### Encoding Process

```c
// Encode packet with NGHAM
int ngham_encode(uint8_t *input, uint16_t input_len,
                 uint8_t *output, uint16_t *output_len);

Steps:
1. Add CRC16 to payload
2. Apply Reed-Solomon FEC encoding
3. Apply CCSDS scrambler
4. Add preamble and sync word
5. Return encoded packet
```

#### Decoding Process

```c
// Decode packet with NGHAM
int ngham_decode(uint8_t *input, uint16_t input_len,
                 uint8_t *output, uint16_t *output_len);

Steps:
1. Detect preamble and sync word
2. Apply CCSDS descrambler
3. Apply Reed-Solomon FEC decoding (error correction)
4. Verify CRC16
5. Return payload if valid, or error code
```

#### Error Correction Capability
- **Correctable Errors**: Up to T errors per codeword
- **Detectable Errors**: Up to 2T errors per codeword
- **T value**: Depends on Reed-Solomon parameters (typically 8-16)

---

## Device-Specific Interfaces

### Si446x Radio Interface

**Communication**: SPI PORT 3
**Chip Select**: GPIO_PIN_8 (active low)
**Clock Speed**: 1-10 MHz (configurable)
**SPI Mode**: 0 or 1

#### Command Structure

```c
// Si446x command format
[CMD] [PARAM1] [PARAM2] ... [PARAMN]

// Wait for CTS (Clear To Send) before each command
uint8_t cts;
do {
    spi_transfer(SPI_PORT_3, 0x44, &cts, 1); // READ_CMD_BUFF
} while (cts != 0xFF);
```

#### Common Commands

| Command | Code | Parameters | Description |
|---------|------|------------|-------------|
| POWER_UP | 0x02 | 6 bytes | Power up and configure |
| GET_INT_STATUS | 0x20 | 0 bytes | Read interrupt status |
| START_TX | 0x31 | 4 bytes | Start transmission |
| START_RX | 0x32 | 7 bytes | Start reception |
| GET_CHIP_STATUS | 0x23 | 0 bytes | Read chip status |
| FIFO_INFO | 0x15 | 2 bytes | Get FIFO status |
| WRITE_TX_FIFO | 0x66 | N bytes | Write to TX FIFO |
| READ_RX_FIFO | 0x77 | N bytes | Read from RX FIFO |
| SET_PROPERTY | 0x11 | N bytes | Set configuration property |
| GET_PROPERTY | 0x12 | 3 bytes | Get configuration property |

#### FIFO Management

```c
// TX FIFO
#define SI446X_TX_FIFO_LEN 128
#define SI446X_TX_FIFO_THRESHOLD 48

// RX FIFO
#define SI446X_RX_FIFO_LEN 128
#define SI446X_RX_FIFO_THRESHOLD 48

// FIFO operations
int si446x_fifo_write(uint8_t *data, uint16_t len);
int si446x_fifo_read(uint8_t *data, uint16_t len);
int si446x_fifo_reset(void);
```

#### Property Groups

```c
// Property format: GROUP.PROPERTY
Examples:
- GLOBAL_CONFIG (0x00)
- INT_CTL (0x01)
- FRR_CTL (0x02)
- PREAMBLE (0x10)
- SYNC (0x11)
- PKT (0x12)
- MODEM (0x20)
- MODEM_CHFLT (0x21)
- PA (0x22)
- FREQ_CONTROL (0x40)
```

### TPS382x Watchdog Interface

**Communication**: GPIO
**MR Pin**: Must be initialized as output with HIGH state

#### Operation

```c
// Initialize watchdog MR pin HIGH (prevent reset during init)
int gpio_init_mr_pin(gpio_pin_t mr_pin);

// Reset watchdog (toggle MR pin)
int tps382x_reset_watchdog(void);

// In watchdog_reset task (1000 ms period):
void task_watchdog_reset(void) {
    while (1) {
        gpio_toggle(WATCHDOG_MR_PIN);
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
```

**Timing Requirements:**
- **Reset Pulse Width**: > 100 ns (typical)
- **Watchdog Timeout**: Configurable (external components)
- **Reset Period**: Must reset within timeout window

---

## Interface Timing and Performance

### SPI Timing

| Parameter | Min | Typ | Max | Unit |
|-----------|-----|-----|-----|------|
| Clock Frequency | 100 | - | 20000 | kHz |
| Setup Time | 10 | - | - | ns |
| Hold Time | 10 | - | - | ns |
| CS to CLK | 50 | - | - | ns |
| CLK to CS | 50 | - | - | ns |

### I2C Timing

**Standard Mode (100 kHz):**
| Parameter | Min | Max | Unit |
|-----------|-----|-----|------|
| Clock Frequency | - | 100 | kHz |
| Setup Time (SDA) | 250 | - | ns |
| Hold Time (SDA) | 0 | - | ns |
| Rise Time | - | 1000 | ns |
| Fall Time | - | 300 | ns |

**Fast Mode (400 kHz):**
| Parameter | Min | Max | Unit |
|-----------|-----|-----|------|
| Clock Frequency | - | 400 | kHz |
| Setup Time (SDA) | 100 | - | ns |
| Hold Time (SDA) | 0 | - | ns |
| Rise Time | - | 300 | ns |
| Fall Time | - | 300 | ns |

### UART Timing

| Baud Rate | Bit Time | Byte Time (8N1) |
|-----------|----------|-----------------|
| 9600 | 104.2 µs | 1.042 ms |
| 19200 | 52.1 µs | 521 µs |
| 38400 | 26.0 µs | 260 µs |
| 57600 | 17.4 µs | 174 µs |
| 115200 | 8.7 µs | 87 µs |

---

## Error Handling

### SPI Error Codes

```c
#define SPI_SUCCESS         0
#define SPI_ERROR          -1
#define SPI_ERROR_TIMEOUT  -2
#define SPI_ERROR_BUSY     -3
#define SPI_ERROR_CONFIG   -4
```

### I2C Error Codes

```c
#define I2C_SUCCESS         0
#define I2C_ERROR          -1
#define I2C_ERROR_TIMEOUT  -2
#define I2C_ERROR_NACK     -3
#define I2C_ERROR_BUS      -4
```

### UART Error Codes

```c
#define UART_SUCCESS        0
#define UART_ERROR         -1
#define UART_ERROR_TIMEOUT -2
#define UART_ERROR_OVERFLOW -3
#define UART_ERROR_FRAME   -4
#define UART_ERROR_PARITY  -5
```

---

## References

- Firmware Architecture: [FIRMWARE_ARCHITECTURE.md](FIRMWARE_ARCHITECTURE.md)
- Pin Mappings: [PIN_MAPPING.md](PIN_MAPPING.md)
- Data Paths: [DATA_PATHS.md](DATA_PATHS.md)
- Si446x Datasheet: Silicon Labs Si446x
- MSP430 User's Guide: Texas Instruments MSP430x5xx/6xx
- I2C Specification: NXP I2C-bus specification
- SPI Overview: Motorola SPI Block Guide
