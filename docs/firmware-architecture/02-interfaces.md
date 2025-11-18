# TTC 2.0 Firmware Communication Interfaces

## Overview

The TTC 2.0 firmware implements multiple communication interfaces to interact with various subsystems and peripherals. This document provides detailed information about each interface, their configurations, and usage patterns.

---

## Interface Summary

| Interface | Direction | Purpose | Protocol | Data Rate | Files |
|-----------|-----------|---------|----------|-----------|-------|
| **SPI Slave** | Bidirectional | OBDH ↔ TTC | CMDPR | Variable | `drivers/spi_slave/` |
| **SPI Master** | Bidirectional | TTC → Radio IC, Flash | Si446x, Generic | 1 MHz | `drivers/spi/` |
| **I2C** | Bidirectional | TTC ↔ Antenna, Sensors | Standard I2C | 100/400 kHz | `drivers/i2c/` |
| **UART** | Output | Debug logging | ASCII | 115200 baud | `drivers/uart/` |
| **GPIO** | Bidirectional | General I/O | Digital | N/A | `drivers/gpio/` |
| **ADC** | Input | Temperature, Analog | 12-bit | Variable | `drivers/adc/` |

---

## SPI Master Interface

Location: `firmware/drivers/spi/`

### Purpose

The SPI master interface provides communication with external peripherals including:
- Si446x Radio IC
- SX127x Radio IC (alternative)
- External flash memory
- Other SPI-capable devices

### Configuration

#### Available Ports

```c
typedef enum {
    SPI_PORT_0 = 0,
    SPI_PORT_1 = 1,
    SPI_PORT_2 = 2,
    SPI_PORT_3 = 3,
    SPI_PORT_4 = 4,
    SPI_PORT_5 = 5
} spi_port_t;
```

#### SPI Modes

```c
typedef enum {
    SPI_MODE_0 = 0,  // CPOL=0, CPHA=0 (Clock idle low, sample on rising edge)
    SPI_MODE_1 = 1,  // CPOL=0, CPHA=1 (Clock idle low, sample on falling edge)
    SPI_MODE_2 = 2,  // CPOL=1, CPHA=0 (Clock idle high, sample on falling edge)
    SPI_MODE_3 = 3   // CPOL=1, CPHA=1 (Clock idle high, sample on rising edge)
} spi_mode_t;
```

#### Clock Speed

```c
spi_init(SPI_PORT_0, 1000000, SPI_MODE_0);  // 1 MHz, Mode 0
```

**Typical Speeds**:
- Radio IC (Si446x): 1 MHz
- Flash memory: 1-8 MHz
- Maximum: Limited by MSP430 clock (typically 16 MHz / 2)

### API Reference

#### Initialization

```c
int spi_init(spi_port_t port, uint32_t speed_hz, spi_mode_t mode);
```

**Parameters**:
- `port`: SPI port number (0-5)
- `speed_hz`: Clock frequency in Hz
- `mode`: SPI clock polarity/phase mode

**Returns**: `0` on success, `-1` on error

**Example**:
```c
spi_init(SPI_PORT_0, 1000000, SPI_MODE_0);
```

---

#### Write Operation

```c
int spi_write(spi_port_t port, uint8_t *data, uint16_t data_len);
```

**Parameters**:
- `port`: SPI port to use
- `data`: Pointer to data buffer
- `data_len`: Number of bytes to write

**Returns**: Number of bytes written

**Process**:
1. Assert chip select (CS low)
2. Transmit bytes sequentially
3. Deassert chip select (CS high)

**Example**:
```c
uint8_t cmd[] = {0x01, 0x02, 0x03};
spi_write(SPI_PORT_0, cmd, 3);
```

---

#### Read Operation

```c
int spi_read(spi_port_t port, uint8_t *data, uint16_t data_len);
```

**Parameters**:
- `port`: SPI port to use
- `data`: Buffer to store received data
- `data_len`: Number of bytes to read

**Returns**: Number of bytes read

**Process**:
1. Assert chip select
2. Transmit dummy bytes (0x00) and capture MISO
3. Deassert chip select

**Example**:
```c
uint8_t buffer[10];
spi_read(SPI_PORT_0, buffer, 10);
```

---

#### Full-Duplex Transfer

```c
int spi_transfer(spi_port_t port, uint8_t *tx_data, uint8_t *rx_data, uint16_t len);
```

**Parameters**:
- `port`: SPI port to use
- `tx_data`: Data to transmit
- `rx_data`: Buffer for received data
- `len`: Number of bytes to transfer

**Returns**: Number of bytes transferred

**Example**:
```c
uint8_t tx[] = {0x01, 0x02};
uint8_t rx[2];
spi_transfer(SPI_PORT_0, tx, rx, 2);
```

---

#### Manual Chip Select Control

```c
void spi_select_slave(spi_port_t port, bool select);
```

**Parameters**:
- `port`: SPI port
- `select`: `true` to assert CS (low), `false` to deassert (high)

**Use Case**: Multi-byte transactions requiring continuous CS assertion

**Example**:
```c
spi_select_slave(SPI_PORT_0, true);   // CS low
spi_write(SPI_PORT_0, cmd, 1);
spi_read(SPI_PORT_0, data, 10);
spi_select_slave(SPI_PORT_0, false);  // CS high
```

---

### Hardware Mapping (MSP430)

Typical pin assignments (verify in `spi.c`):

| Port | SCLK | MOSI | MISO | CS |
|------|------|------|------|----|
| 0 | P1.5 | P1.6 | P1.7 | Software |
| 1 | P2.2 | P2.0 | P2.1 | Software |
| 2 | P3.2 | P3.0 | P3.1 | Software |

**Note**: Chip select is typically GPIO-controlled, not hardware CS

---

## SPI Slave Interface

Location: `firmware/drivers/spi_slave/`

### Purpose

The SPI slave interface enables communication with the satellite's OBDH (On-Board Data Handling) computer. The TTC module acts as a slave device responding to OBDH requests.

### Key Features

- **DMA-based transfers** for efficient CPU usage
- **Dynamic packet sizing** for variable-length transfers
- **Interrupt-driven operation**
- **Hardcoded to SPI_PORT_2** for OBDH communication

### Configuration

**Fixed Port**: `SPI_PORT_2`
**Mode**: Determined by OBDH master
**Speed**: Controlled by OBDH master clock

### API Reference

#### Initialization

```c
int spi_slave_init(spi_port_t port);
```

**Parameters**:
- `port`: SPI port (typically SPI_PORT_2)

**Returns**: `0` on success

**Example**:
```c
spi_slave_init(SPI_PORT_2);
```

---

#### DMA Write (Prepare TX Buffer)

```c
void spi_slave_dma_write(uint8_t *data, uint16_t data_len);
```

**Parameters**:
- `data`: Pointer to data to transmit
- `data_len`: Number of bytes

**Usage**: Called before OBDH master initiates transfer

**Example**:
```c
uint8_t response[50];
// ... prepare response ...
spi_slave_dma_write(response, 50);
```

---

#### DMA Read (Retrieve RX Buffer)

```c
void spi_slave_dma_read(uint8_t *data, uint16_t data_len);
```

**Parameters**:
- `data`: Buffer to store received data
- `data_len`: Number of bytes to read

**Usage**: Called after OBDH master completes transfer

**Example**:
```c
uint8_t received[50];
spi_slave_dma_read(received, 50);
```

---

#### Change Transfer Size

```c
void spi_slave_dma_change_transfer_size(uint16_t new_size);
```

**Parameters**:
- `new_size`: New DMA transfer size in bytes

**Usage**: Dynamically adjust DMA buffer size for different packet lengths

**Example**:
```c
// Switch from 7-byte command to 230-byte packet
spi_slave_dma_change_transfer_size(230);
```

---

#### Check Data Available

```c
bool spi_slave_read_available(void);
```

**Returns**: `true` if new data received, `false` otherwise

**Usage**: Poll for incoming data from OBDH

**Example**:
```c
if (spi_slave_read_available()) {
    spi_slave_dma_read(buffer, size);
    process_command(buffer);
}
```

---

### DMA Transfer Flow

```
┌──────────────────────┐
│  OBDH Master         │
└──────┬───────────────┘
       │ Initiates SPI transfer
       v
┌──────────────────────────────────┐
│  MSP430 DMA Controller           │
│  - Automatically transfers bytes │
│  - No CPU intervention           │
└──────┬───────────────────────────┘
       │ Transfer complete interrupt
       v
┌──────────────────────────────────┐
│  OBDH Server Task                │
│  - Detects new data              │
│  - Calls spi_slave_dma_read()    │
└──────────────────────────────────┘
```

**Benefits**:
- CPU free for other tasks during transfer
- Deterministic timing
- Low latency response

---

## I2C Interface

Location: `firmware/drivers/i2c/`

### Purpose

I2C (Inter-Integrated Circuit) bus for low-speed peripheral communication:
- ISIS Antenna module
- INA22x Power sensors
- TCA4311A I2C buffer/extender
- Temperature sensors
- Other I2C devices

### Configuration

#### Available Ports

```c
typedef enum {
    I2C_PORT_0 = 0,
    I2C_PORT_1 = 1,
    I2C_PORT_2 = 2
} i2c_port_t;
```

#### Clock Speed

```c
typedef enum {
    I2C_SPEED_100KHZ = 100000,   // Standard mode
    I2C_SPEED_400KHZ = 400000    // Fast mode
} i2c_speed_t;
```

### API Reference

#### Initialization

```c
int i2c_init(i2c_port_t port, uint32_t speed_hz);
```

**Parameters**:
- `port`: I2C port (0-2)
- `speed_hz`: Clock frequency (100000 or 400000)

**Returns**: `0` on success

**Example**:
```c
i2c_init(I2C_PORT_0, I2C_SPEED_100KHZ);
```

---

#### Write to Slave

```c
int i2c_write(i2c_port_t port, uint8_t slave_addr, uint8_t *data, uint16_t data_len);
```

**Parameters**:
- `port`: I2C port to use
- `slave_addr`: 7-bit slave address (not shifted)
- `data`: Data to write
- `data_len`: Number of bytes

**Returns**: `0` on success, `-1` on NACK or timeout

**Timeout**: 10000 cycles

**Example**:
```c
uint8_t config[] = {0x00, 0x1F};  // Register 0x00 = 0x1F
i2c_write(I2C_PORT_0, 0x40, config, 2);
```

---

#### Read from Slave

```c
int i2c_read(i2c_port_t port, uint8_t slave_addr, uint8_t *data, uint16_t data_len);
```

**Parameters**:
- `port`: I2C port to use
- `slave_addr`: 7-bit slave address
- `data`: Buffer to store read data
- `data_len`: Number of bytes to read

**Returns**: Number of bytes read, `-1` on error

**Example**:
```c
uint8_t temp_data[2];
i2c_read(I2C_PORT_0, 0x48, temp_data, 2);
```

---

#### Register Read (Write-Then-Read)

Common I2C pattern for reading specific registers:

```c
// Write register address, then read data
uint8_t reg_addr = 0x05;
i2c_write(I2C_PORT_0, 0x40, &reg_addr, 1);
i2c_read(I2C_PORT_0, 0x40, buffer, 4);
```

---

### Device Usage Examples

#### Antenna Module (ISIS)

Location: `firmware/drivers/isis_antenna/`

```c
#define ISIS_ANTENNA_I2C_ADDR  0x33

// Deploy antenna
uint8_t deploy_cmd[] = {0xA0, 0x01};  // Deploy antenna 1
i2c_write(I2C_PORT_1, ISIS_ANTENNA_I2C_ADDR, deploy_cmd, 2);

// Read telemetry
uint8_t telem[16];
i2c_read(I2C_PORT_1, ISIS_ANTENNA_I2C_ADDR, telem, 16);
```

#### Power Sensor (INA22x)

Location: `firmware/drivers/ina22x/`

```c
#define INA22X_ADDR  0x40

// Read voltage register (0x02)
uint8_t reg = 0x02;
uint8_t voltage[2];
i2c_write(I2C_PORT_0, INA22X_ADDR, &reg, 1);
i2c_read(I2C_PORT_0, INA22X_ADDR, voltage, 2);
```

---

### Error Handling

**Common I2C Errors**:
1. **NACK**: Slave address not acknowledged
   - Check slave address (7-bit, not 8-bit)
   - Verify slave is powered and responsive
2. **Timeout**: Slave clock stretching too long
   - Check pull-up resistors (typically 4.7kΩ)
   - Verify slave is not stuck
3. **Bus Lock**: SDA or SCL stuck low
   - Power cycle slave device
   - Send clock pulses to release bus

**Debug Tip**: Use oscilloscope or logic analyzer to verify:
- START/STOP conditions
- ACK/NACK bits
- Data validity

---

## UART Interface

Location: `firmware/drivers/uart/`

### Purpose

UART (Universal Asynchronous Receiver/Transmitter) for:
- Debug logging (sys_log)
- Ground test interface
- Firmware diagnostics

### Configuration

#### Available Ports

```c
typedef enum {
    UART_PORT_0 = 0,
    UART_PORT_1 = 1,
    UART_PORT_2 = 2
} uart_port_t;
```

#### UART Configuration Structure

```c
typedef struct {
    uint32_t baudrate;       // Baud rate (9600, 115200, etc.)
    uint8_t data_bits;       // 5, 6, 7, or 8
    uint8_t parity_bits;     // 0 (none), 1 (odd), 2 (even)
    uint8_t stop_bits;       // 1 or 2
} uart_config_t;
```

### API Reference

#### Initialization

```c
int uart_init(uart_port_t port, uart_config_t config);
```

**Example**:
```c
uart_config_t cfg = {
    .baudrate = 115200,
    .data_bits = 8,
    .parity_bits = 0,  // No parity
    .stop_bits = 1
};
uart_init(UART_PORT_0, cfg);
```

---

#### Write (Blocking)

```c
void uart_write(uart_port_t port, uint8_t *data, uint16_t data_len);
```

**Parameters**:
- `port`: UART port
- `data`: Data to transmit
- `data_len`: Number of bytes

**Example**:
```c
char *msg = "Hello, World!\r\n";
uart_write(UART_PORT_0, (uint8_t*)msg, strlen(msg));
```

---

#### Read Available Data

```c
uint16_t uart_read_available(uart_port_t port);
```

**Returns**: Number of bytes in RX buffer

**Example**:
```c
if (uart_read_available(UART_PORT_0) > 0) {
    // Data ready
}
```

---

#### Read Data

```c
int uart_read(uart_port_t port, uint8_t *data, uint16_t data_len);
```

**Returns**: Number of bytes actually read

**Example**:
```c
uint8_t buffer[32];
uint16_t count = uart_read(UART_PORT_0, buffer, 32);
```

---

#### Flush RX Buffer

```c
void uart_flush(uart_port_t port);
```

**Usage**: Clear receive buffer

---

#### Enable/Disable RX

```c
void uart_rx_enable(uart_port_t port);
void uart_rx_disable(uart_port_t port);
```

**Usage**: Power management - disable RX when not needed

---

### System Logger Integration

Location: `firmware/system/sys_log/`

**Default Configuration**:
- Port: UART_PORT_0
- Baudrate: 115200
- Format: 8N1 (8 data, no parity, 1 stop)

**Usage**:
```c
sys_log_print("System initialized\n");
sys_log_print_hex_array(buffer, 16);  // Hex dump
```

**Output Format**:
```
[12345] System initialized
[12346] Packet received: 01 02 03 04 05
```

**Note**: Logging is disabled in flight builds to save power

---

## GPIO Interface

Location: `firmware/drivers/gpio/`

### Purpose

General-purpose digital I/O for:
- Radio control pins (SDN, NIRQ)
- LED control
- Chip select lines
- Interrupt inputs

### API Reference

#### Set Pin Mode

```c
void gpio_set_mode(gpio_pin_t pin, gpio_mode_t mode);
```

**Modes**:
- `GPIO_MODE_INPUT`: High-impedance input
- `GPIO_MODE_OUTPUT`: Push-pull output
- `GPIO_MODE_INPUT_PULLUP`: Input with internal pull-up
- `GPIO_MODE_INPUT_PULLDOWN`: Input with internal pull-down

---

#### Write Pin

```c
void gpio_set_pin(gpio_pin_t pin, bool level);
```

**Parameters**:
- `pin`: GPIO pin identifier
- `level`: `true` for HIGH, `false` for LOW

---

#### Read Pin

```c
bool gpio_get_pin(gpio_pin_t pin);
```

**Returns**: Current pin level

---

#### Toggle Pin

```c
void gpio_toggle_pin(gpio_pin_t pin);
```

**Usage**: Efficient pin toggling (e.g., LED blinking)

---

## ADC Interface

Location: `firmware/drivers/adc/`

### Purpose

Analog-to-Digital Converter for:
- Internal temperature sensor
- Voltage monitoring
- Analog sensor inputs

### Configuration

- **Resolution**: 12-bit (0-4095)
- **Reference**: Configurable (internal 2.5V or VCC)
- **Channels**: Multiple ADC channels available

### API Reference

```c
uint16_t adc_read(adc_channel_t channel);
```

**Returns**: 12-bit ADC value (0-4095)

**Example**:
```c
uint16_t temp_raw = adc_read(ADC_CHANNEL_TEMP);
// Convert to Kelvin (see temp_sensor device driver)
```

---

## Interface Selection Guide

### When to Use Each Interface

| Requirement | Interface | Reason |
|-------------|-----------|--------|
| High-speed data (>1 Mbps) | SPI Master | Fastest serial interface |
| Multiple devices on shared bus | I2C | Multi-device support, 2-wire |
| Simple point-to-point | UART | Easy debugging, no clock |
| Critical timing, low CPU | SPI Slave (DMA) | DMA offloads CPU |
| Digital control signals | GPIO | Direct pin access |
| Analog measurements | ADC | Only option for analog |

### Performance Comparison

| Interface | Max Speed | CPU Load | Bus Type | Distance |
|-----------|-----------|----------|----------|----------|
| SPI Master | 8 Mbps | Low | Point-to-point | Short (< 1m) |
| SPI Slave (DMA) | 8 Mbps | Very Low | Point-to-point | Short |
| I2C | 400 kbps | Medium | Multi-drop | Medium (< 10m) |
| UART | 115.2 kbps | Low | Point-to-point | Long (< 100m) |
| GPIO | N/A | Very Low | Single wire | Short |

---

## Related Documentation

- [Datapath Documentation](01-datapath.md)
- [Task Architecture](03-tasks.md)
- [CMDPR Protocol](04-protocols.md)

---

## Troubleshooting

### SPI Issues

**Problem**: No data received
- Verify clock polarity/phase (mode)
- Check chip select timing
- Measure SCLK with scope

**Problem**: Corrupted data
- Reduce clock speed
- Check signal integrity
- Verify proper grounding

### I2C Issues

**Problem**: NACK on address
- Verify 7-bit address (not 8-bit with R/W)
- Check pull-up resistors (4.7kΩ typical)
- Scan bus for devices

**Problem**: Bus lockup
- Power cycle slave device
- Send 9 clock pulses to release SDA
- Check for short circuits

### UART Issues

**Problem**: Garbage characters
- Verify matching baud rates
- Check crystal/clock accuracy
- Ensure common ground

**Problem**: No data received
- Verify RX is enabled
- Check TX/RX not swapped
- Measure voltage levels
