# TTC 2.0 Interface Documentation

## Overview

This document describes all hardware and software interfaces in the TTC 2.0 firmware for STM32L476RG.

---

## Table of Contents

1. [Hardware Interfaces](#1-hardware-interfaces)
   - SPI
   - I2C
   - UART
   - GPIO
   - ADC
2. [Software Interfaces](#2-software-interfaces)
   - Driver APIs
   - Device APIs
   - Task Communication
3. [External Subsystem Interfaces](#3-external-subsystem-interfaces)
   - OBDH
   - EPS
4. [Radio Interface](#4-radio-interface)
5. [Debug Interfaces](#5-debug-interfaces)

---

## 1. Hardware Interfaces

### 1.1 SPI (Serial Peripheral Interface)

The TTC uses SPI for radio module communication.

#### SPI Configuration

**STM32L476RG SPI Peripherals:**
- SPI1: Radio transceiver (Si446x or SX127x)
- SPI2: Reserved for expansion
- SPI3: Reserved for expansion

#### SPI1 - Radio Interface

**Pins:**
- **PA5**: SCK (Clock) - AF5
- **PA6**: MISO (Master In Slave Out) - AF5
- **PA7**: MOSI (Master Out Slave In) - AF5
- **PA4**: NSS (Chip Select) - GPIO Output

**Configuration:**
```c
/* SPI Parameters */
Mode: Master
Clock Speed: 4 MHz (max for Si446x/SX127x)
Data Size: 8-bit
Clock Polarity: Low (CPOL = 0)
Clock Phase: 1st Edge (CPHA = 0)
NSS: Software managed (GPIO)
Bit Order: MSB first
```

**API Example:**
```c
#include <drivers/spi/spi.h>

/* Initialize SPI */
spi_config_t spi_conf = {
    .speed_hz = 4000000,
    .mode = SPI_MODE_0  /* CPOL=0, CPHA=0 */
};
spi_init(SPI_PORT_0, spi_conf);

/* Transfer data */
uint8_t tx_data[10] = {0x01, 0x02, ...};
uint8_t rx_data[10];
spi_transfer(SPI_PORT_0, tx_data, rx_data, 10);
```

**Timing Characteristics:**
- Minimum CS Setup Time: 100 ns
- Minimum CS Hold Time: 100 ns
- Maximum SPI Clock: 10 MHz
- Typical Transfer Rate: 4 MHz (250 KB/s)

---

### 1.2 I2C (Inter-Integrated Circuit)

Used for sensor communication and bus buffering.

#### I2C Configuration

**STM32L476RG I2C Peripherals:**
- I2C1: Primary sensor bus
- I2C2: Reserved/Expansion
- I2C3: Reserved

#### I2C1 - Sensor Bus

**Pins:**
- **PB6**: SCL (Clock) - AF4
- **PB7**: SDA (Data) - AF4

**Configuration:**
```c
/* I2C Parameters */
Speed: 400 kHz (Fast Mode)
Addressing: 7-bit
Clock Stretching: Enabled
General Call: Disabled
```

**Connected Devices:**

| Device | Address | Function |
|--------|---------|----------|
| INA220 | 0x40 | Voltage/Current Monitor |
| INA226 | 0x41 | Voltage/Current Monitor |
| TMP102 | 0x48 | Temperature Sensor |
| TCA4311A | 0x-- | I2C Bus Buffer (transparent) |

**API Example:**
```c
#include <drivers/i2c/i2c.h>

/* Write to I2C device */
uint8_t dev_addr = 0x48;  /* TMP102 */
uint8_t reg_addr = 0x00;  /* Temperature register */
uint8_t data[2];
i2c_write(dev_addr, &reg_addr, 1);
i2c_read(dev_addr, data, 2);

/* Temperature conversion */
int16_t temp_raw = (data[0] << 4) | (data[1] >> 4);
float temp_c = temp_raw * 0.0625;
```

**Error Handling:**
- **NACK Detection**: Retry up to 3 times
- **Bus Busy**: Wait with timeout (100 ms)
- **Clock Stretch Timeout**: 25 ms
- **SCL Low Timeout**: 25 ms (bus recovery)

---

### 1.3 UART (Universal Asynchronous Receiver/Transmitter)

Used for subsystem communication and debugging.

#### UART Configuration

**STM32L476RG USART Peripherals:**
- USART1: Debug console
- USART2: OBDH interface
- UART4: EPS interface (if available)

#### USART1 - Debug Console

**Pins:**
- **PA9**: TX (Transmit) - AF7
- **PA10**: RX (Receive) - AF7

**Configuration:**
```c
/* UART Parameters */
Baud Rate: 115200 bps
Data Bits: 8
Parity: None
Stop Bits: 1
Flow Control: None
```

**API Example:**
```c
#include <drivers/uart/uart.h>

/* Initialize UART */
uart_config_t uart_conf = {
    .baudrate = 115200,
    .data_bits = 8,
    .parity = UART_NO_PARITY,
    .stop_bits = 1
};
uart_init(UART_PORT_0, uart_conf);

/* Send string */
const char *msg = "TTC Debug Console\r\n";
uart_write(UART_PORT_0, (uint8_t*)msg, strlen(msg));

/* Receive with timeout */
uint8_t rx_byte;
if (uart_read(UART_PORT_0, &rx_byte, 1, 1000) == 0) {
    /* Process received byte */
}
```

#### USART2 - OBDH Interface

**Pins:**
- **PA2**: TX - AF7
- **PA3**: RX - AF7

**Configuration:**
- Same as USART1 (115200 bps, 8N1)
- Interrupt-driven RX
- DMA for large transfers (optional)

#### Protocol

**Packet Format:**
```
┌─────┬─────┬──────┬─────────┬─────┐
│ SOF │ LEN │ TYPE │ PAYLOAD │ CRC │
└─────┴─────┴──────┴─────────┴─────┘
  1B    1B     1B    0-255B    2B
```

- **SOF**: 0x7E
- **LEN**: Payload length
- **TYPE**: Message type
- **PAYLOAD**: Variable length data
- **CRC**: CRC-16 CCITT (0x1021)

---

### 1.4 GPIO (General Purpose I/O)

GPIO pins used for control signals, status indicators, and hardware detection.

#### GPIO Pin Assignments

**Output Pins:**

| Pin | Function | Initial State |
|-----|----------|---------------|
| PA8 | LED Heartbeat | Low |
| PB0 | Radio Reset | High |
| PB1 | Radio Shutdown | High |
| PC6 | Watchdog MR (Manual Reset) | High |
| PD0 | Antenna Deploy Enable | Low |

**Input Pins:**

| Pin | Function | Pull Mode |
|-----|----------|-----------|
| PC2 | HW Version Bit 0 | Pull-down |
| PC3 | HW Version Bit 1 | Pull-down |
| PB4 | Radio GPIO0 (Interrupt) | Pull-up |
| PB5 | Radio GPIO1 (CTS) | Pull-up |

**API Example:**
```c
#include <drivers/gpio/gpio.h>

/* Initialize output pin */
gpio_config_t gpio_conf = {
    .mode = GPIO_MODE_OUTPUT
};
gpio_init(GPIO_PIN_0, gpio_conf);  /* PA0 */

/* Set pin high */
gpio_set_state(GPIO_PIN_0, GPIO_STATE_HIGH);

/* Initialize input pin */
gpio_conf.mode = GPIO_MODE_INPUT;
gpio_init(GPIO_PIN_34, gpio_conf);  /* PC2 - HW Ver Bit 0 */

/* Read pin state */
int state = gpio_get_state(GPIO_PIN_34);
```

#### Interrupt Configuration

```c
/* STM32 EXTI Configuration for Radio Interrupt */
GPIO: PB4 (GPIO_PIN_20)
EXTI Line: EXTI4
Trigger: Falling Edge
Priority: 5 (Medium)
ISR: EXTI4_IRQHandler()
```

---

### 1.5 ADC (Analog-to-Digital Converter)

Used for analog signal monitoring (optional).

#### ADC Configuration

**STM32L476RG ADC:**
- ADC1: 12-bit resolution
- Channels: 16 external + 3 internal
- Sample Time: Configurable (2.5 - 640.5 ADC cycles)
- Reference: VDD (3.3V)

**Assigned Channels:**

| Pin | ADC Channel | Function |
|-----|-------------|----------|
| PC0 | ADC1_IN1 | Reserved |
| PC1 | ADC1_IN2 | Reserved |
| PC4 | ADC1_IN13 | Reserved |
| PC5 | ADC1_IN14 | Reserved |
| - | ADC_IN17 | Internal VREFINT |
| - | ADC_IN18 | Internal Temp Sensor |

**API Example:**
```c
#include <drivers/adc/adc.h>

/* Read ADC channel */
uint16_t adc_value = adc_read(ADC_CH_0);  /* PC0 */

/* Convert to voltage */
float voltage = (adc_value * 3.3f) / 4096.0f;
```

---

## 2. Software Interfaces

### 2.1 Driver Layer APIs

All drivers follow a common interface pattern.

#### Initialization Pattern

```c
int driver_init(driver_port_t port, driver_config_t config);
```

**Returns:**
- `0`: Success
- `negative`: Error code

#### Read/Write Pattern

```c
int driver_read(driver_port_t port, uint8_t *data, uint16_t len);
int driver_write(driver_port_t port, const uint8_t *data, uint16_t len);
```

#### Error Codes

```c
#define ERR_NONE         0
#define ERR_INVALID     -1
#define ERR_BUSY        -2
#define ERR_TIMEOUT     -3
#define ERR_NO_DATA     -4
#define ERR_CRC         -5
```

---

### 2.2 Device Layer APIs

Higher-level device interfaces.

#### Radio Device API

```c
/* Initialize radio */
int radio_init(radio_config_t *config);

/* Set frequency */
int radio_set_frequency(uint32_t freq_hz);

/* Set TX power */
int radio_set_power(int8_t power_dbm);

/* Send packet */
int radio_send(const uint8_t *data, uint16_t len);

/* Receive packet (blocking) */
int radio_recv(uint8_t *data, uint16_t max_len, uint32_t timeout_ms);

/* Get RSSI */
int16_t radio_get_rssi(void);

/* Enter sleep mode */
int radio_sleep(void);
```

#### Sensor Device API

```c
/* INA22x API */
int ina22x_init(uint8_t i2c_addr);
int ina22x_read_voltage(uint8_t i2c_addr, uint16_t *voltage_mv);
int ina22x_read_current(uint8_t i2c_addr, int16_t *current_ma);
int ina22x_read_power(uint8_t i2c_addr, uint16_t *power_mw);

/* TMP102 API */
int tmp102_init(uint8_t i2c_addr);
int tmp102_read_temp(uint8_t i2c_addr, int16_t *temp_c_x100);
```

---

### 2.3 Task Communication Interfaces

Tasks communicate via FreeRTOS primitives.

#### Queue Interface

```c
/* Create queue */
QueueHandle_t cmd_queue = xQueueCreate(10, sizeof(command_t));

/* Send to queue (from task) */
command_t cmd = {.id = CMD_RESET, .param = 0};
xQueueSend(cmd_queue, &cmd, portMAX_DELAY);

/* Receive from queue */
command_t rx_cmd;
if (xQueueReceive(cmd_queue, &rx_cmd, pdMS_TO_TICKS(100)) == pdTRUE) {
    /* Process command */
}

/* Send from ISR */
BaseType_t xHigherPriorityTaskWoken = pdFALSE;
xQueueSendFromISR(cmd_queue, &cmd, &xHigherPriorityTaskWoken);
portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
```

#### Semaphore Interface

```c
/* Create mutex */
SemaphoreHandle_t spi_mutex = xSemaphoreCreateMutex();

/* Take mutex */
if (xSemaphoreTake(spi_mutex, pdMS_TO_TICKS(100)) == pdTRUE) {
    /* Critical section - access shared resource */
    spi_transfer(...);

    /* Release mutex */
    xSemaphoreGive(spi_mutex);
}
```

---

## 3. External Subsystem Interfaces

### 3.1 OBDH Interface

**Physical Layer:** UART (115200 bps, 8N1)

**Connector:** TBD (3-pin: TX, RX, GND)

#### Message Types (TTC → OBDH)

| Type | ID | Description | Payload |
|------|-----|-------------|---------|
| Status | 0x01 | TTC status update | 20 bytes |
| Telecommand | 0x02 | Received ground command | Variable |
| Telemetry | 0x03 | TTC telemetry data | 60 bytes |

#### Message Types (OBDH → TTC)

| Type | ID | Description | Payload |
|------|-----|-------------|---------|
| Command | 0x11 | OBDH command to TTC | Variable |
| Config | 0x12 | Configuration update | Variable |
| Time Sync | 0x13 | System time update | 4 bytes |

**API:**
```c
/* Send message to OBDH */
int obdh_send_status(ttc_status_t *status);
int obdh_send_telecommand(uint8_t *tc_data, uint16_t len);

/* Process received OBDH message */
void obdh_rx_callback(uint8_t type, uint8_t *payload, uint16_t len);
```

---

### 3.2 EPS Interface

**Physical Layer:** UART (115200 bps, 8N1)

**Connector:** TBD (3-pin: TX, RX, GND)

#### Message Types (EPS → TTC)

| Type | ID | Description | Payload |
|------|-----|-------------|---------|
| Power Status | 0x21 | Battery, solar, bus voltages | 12 bytes |
| Low Power | 0x22 | Low power warning | 1 byte |
| Shutdown | 0x23 | Shutdown request | 0 bytes |

#### Message Types (TTC → EPS)

| Type | ID | Description | Payload |
|------|-----|-------------|---------|
| Power Request | 0x31 | Request power status | 0 bytes |
| ACK | 0x32 | Acknowledge shutdown | 0 bytes |

**API:**
```c
/* Request power status from EPS */
int eps_request_status(void);

/* Process EPS message */
void eps_rx_callback(uint8_t type, uint8_t *payload, uint16_t len);

/* Handle low power mode */
void eps_enter_low_power(void);
```

---

## 4. Radio Interface

### 4.1 Si446x Radio

**Interface:** SPI (4 MHz)

**Additional Signals:**
- **SDN**: Shutdown (active high) - PB1
- **NIRQ**: Interrupt (active low) - PB4
- **GPIO1**: CTS (Clear to Send) - PB5

#### Command Interface

**Command Format:**
```
┌─────┬──────┬──────┬─────────┐
│ CMD │ ARG0 │ ARG1 │   ...   │
└─────┴──────┴──────┴─────────┘
  1B    1B     1B     N bytes
```

**Response Format:**
```
┌─────────┬──────┬──────┬─────────┐
│ CTS=0xFF│ VAL0 │ VAL1 │   ...   │
└─────────┴──────┴──────┴─────────┘
    1B      1B     1B     N bytes
```

**Common Commands:**

| Command | Code | Description |
|---------|------|-------------|
| NOP | 0x00 | No operation |
| PART_INFO | 0x01 | Get part information |
| POWER_UP | 0x02 | Power up radio |
| GET_INT_STATUS | 0x20 | Get interrupt status |
| START_TX | 0x31 | Start transmission |
| START_RX | 0x32 | Start reception |
| WRITE_TX_FIFO | 0x66 | Write to TX FIFO |
| READ_RX_FIFO | 0x77 | Read from RX FIFO |

**API:**
```c
int si446x_init(void);
int si446x_cmd(uint8_t *cmd, uint8_t cmd_len, uint8_t *resp, uint8_t resp_len);
int si446x_set_frequency(uint32_t freq_hz);
int si446x_tx_packet(uint8_t *data, uint8_t len);
int si446x_rx_packet(uint8_t *data, uint8_t *len);
```

---

### 4.2 SX127x Radio

**Interface:** SPI (4 MHz)

**Additional Signals:**
- **RESET**: Reset (active low) - PB0
- **DIO0**: RX/TX Done interrupt - PB4
- **DIO1**: CAD detected / FHSS - PB5

#### Register Interface

**Register Access:**
- **Write**: `0x80 | address`
- **Read**: `0x00 | address`

**Key Registers:**

| Address | Name | Description |
|---------|------|-------------|
| 0x00 | FIFO | FIFO data input/output |
| 0x01 | OpMode | Operating mode control |
| 0x06-0x08 | FrfMsb/Mid/Lsb | RF carrier frequency |
| 0x09 | PaConfig | PA output power |
| 0x12 | IrqFlags | Interrupt flags |
| 0x1B | RssiValue | Current RSSI value |

**API:**
```c
int sx127x_init(void);
uint8_t sx127x_read_reg(uint8_t addr);
void sx127x_write_reg(uint8_t addr, uint8_t value);
int sx127x_set_frequency(uint32_t freq_hz);
int sx127x_tx_packet(uint8_t *data, uint8_t len);
int sx127x_rx_packet(uint8_t *data, uint8_t *len);
```

---

## 5. Debug Interfaces

### 5.1 SWD (Serial Wire Debug)

**Pins:**
- **PA13**: SWDIO (Data)
- **PA14**: SWCLK (Clock)
- **PB3**: SWO (Serial Wire Output) - Optional

**Tools:**
- ST-Link V2/V3
- J-Link
- OpenOCD

**Features:**
- Breakpoints
- Single-step execution
- Memory inspection
- Flash programming
- SWO trace output

---

### 5.2 Debug Console (USART1)

**Configuration:**
- **Baud**: 115200 bps
- **Format**: 8N1

**Commands:**

| Command | Description |
|---------|-------------|
| `help` | Show available commands |
| `status` | Display system status |
| `reset` | Software reset |
| `tasks` | List FreeRTOS tasks |
| `heap` | Show heap usage |
| `radio` | Radio status |

---

## 6. Interface Timing Diagrams

### 6.1 SPI Transaction (Radio)

```
CS   ────┐           ┌────────────
         └───────────┘

SCK  ──┐ ┌─┐ ┌─┐ ┌─┐ ┌────────
       └─┘ └─┘ └─┘ └─┘

MOSI ─────< D7 >< D6 >< D5 >─────
         (Command byte)

MISO ─────────────────< D7 >─────
                    (Response)
```

### 6.2 I2C Transaction (Sensor Read)

```
SDA  ──┐S┌──┐A┌──────┐A┌─┐Sr┌──┐A┌───────┐N┌─┐P
       └─┘└──┘└──────┘└─┘  └──┘└───────┘└─┘
       Start|Addr+W|ACK|Reg|A|Sr|Addr+R|A|Data|NA|Stop

SCL  ──┐_┌─┐_┌─┐_┌─┐_┌─┐_┌─┐_┌─┐_┌─┐_┌─┐_┌─┐_┌─
       └─┘ └─┘ └─┘ └─┘ └─┘ └─┘ └─┘ └─┘ └─┘
```

---

## Revision History

| Version | Date | Author | Description |
|---------|------|--------|-------------|
| 1.0 | 2024-11-18 | Port Team | Initial interface documentation for STM32 port |
