# TTC2 Firmware Pin Mapping and GPIO Configuration

## Overview

The TTC2 firmware uses an MSP430F5659 or MSP430F6659 microcontroller with 70 GPIO pins mapped across 9 ports. This document provides detailed pin assignments for all peripherals and interfaces.

## GPIO Pin Abstraction

The firmware uses a logical GPIO pin numbering system (GPIO_PIN_0 through GPIO_PIN_69) that maps to physical MSP430 ports:

### GPIO to Physical Port Mapping

| GPIO Range | Physical Port | Pin Numbers |
|------------|---------------|-------------|
| GPIO_PIN_0 to GPIO_PIN_7 | Port 1 (P1) | P1.0 - P1.7 |
| GPIO_PIN_8 to GPIO_PIN_15 | Port 2 (P2) | P2.0 - P2.7 |
| GPIO_PIN_16 to GPIO_PIN_23 | Port 3 (P3) | P3.0 - P3.7 |
| GPIO_PIN_24 to GPIO_PIN_31 | Port 4 (P4) | P4.0 - P4.7 |
| GPIO_PIN_32 to GPIO_PIN_39 | Port 5 (P5) | P5.0 - P5.7 |
| GPIO_PIN_40 to GPIO_PIN_47 | Port 6 (P6) | P6.0 - P6.7 |
| GPIO_PIN_48 to GPIO_PIN_53 | Port 7 (P7) | P7.2 - P7.7 |
| GPIO_PIN_54 to GPIO_PIN_59 | Port 8 (P8) | P8.0 - P8.5 |
| GPIO_PIN_60 to GPIO_PIN_69 | Port 9/J (P9/PJ) | P9.0 - P9.9 |

## SPI Interface Pin Assignments

The firmware supports 6 SPI ports using the MSP430's eUSCI modules:

### SPI PORT 0 (eUSCI_A0)
**Purpose**: General purpose SPI
- **Module**: USCI_A0
- **Clock Speed**: 1 MHz (configurable via CONFIG_SPI_PORT_0_SPEED_BPS)
- **Pin Assignments**:
  - **CLK**: P2.0 (GPIO_PIN_8)
  - **MOSI**: P2.4 (GPIO_PIN_12)
  - **MISO**: P2.5 (GPIO_PIN_13)
  - **CS**: Not assigned (software controlled if needed)

### SPI PORT 1 (eUSCI_B0)
**Purpose**: General purpose SPI
- **Module**: USCI_B0
- **Pin Assignments**:
  - **CLK**: P8.1 (GPIO_PIN_55)
  - **MOSI**: P8.2 (GPIO_PIN_56)
  - **MISO**: P8.3 (GPIO_PIN_57)
  - **CS**: Not assigned (software controlled if needed)

### SPI PORT 2 (eUSCI_B1)
**Purpose**: OBDH Communication (can also be used for other peripherals)
- **Module**: USCI_B1
- **Pin Assignments**:
  - **CLK**: P9.1 (GPIO_PIN_61)
  - **MOSI**: P9.2 (GPIO_PIN_62)
  - **MISO**: P9.3 (GPIO_PIN_63)
  - **CS0**: P9.2 (GPIO_PIN_66) - OBDH select line

### SPI PORT 3 (eUSCI_A1)
**Purpose**: Radio Transceiver (Si446x/SX127x)
- **Module**: USCI_A1
- **Pin Assignments**:
  - **CLK**: P2.1 (GPIO_PIN_9)
  - **MOSI**: P2.2 (GPIO_PIN_10)
  - **MISO**: P2.3 (GPIO_PIN_11)
  - **CS0**: P2.0 (GPIO_PIN_8) - Radio chip select
- **Additional Radio Control Pins** (SX127x):
  - **RESET**: P3.0 (GPIO_PIN_16)
  - **nIRQ**: P3.1 (GPIO_PIN_17)

### SPI PORT 4 (eUSCI_B2)
**Purpose**: General purpose SPI
- **Module**: USCI_B2
- **Pin Assignments**:
  - **CLK**: P8.1 (GPIO_PIN_55)
  - **MOSI**: P8.5 (GPIO_PIN_59)
  - **MISO**: P8.6 (GPIO_PIN_60)
  - **CS**: Not assigned (software controlled if needed)

### SPI PORT 5 (eUSCI_B3)
**Purpose**: General purpose SPI
- **Module**: USCI_B3
- **Pin Assignments**:
  - **CLK**: P9.1 (GPIO_PIN_61)
  - **MOSI**: P9.5 (GPIO_PIN_65)
  - **MISO**: P9.6 (GPIO_PIN_66)
  - **CS**: Not assigned (software controlled if needed)

### SPI Slave Interface
**Purpose**: OBDH Master Communication
- **Control Pins**:
  - **EN (Enable)**: GPIO_PIN_69 (P9.9)
  - **RDY (Ready)**: GPIO_PIN_62 (P8.6)
- **Protocol**: CMDPR (Command/Parameter)
- **Max Packet Size**: 220 bytes

## I2C Interface Pin Assignments

The firmware supports 3 I2C ports using the MSP430's eUSCI_B modules in I2C mode:

### I2C PORT 0 (eUSCI_B0)
**Purpose**: Power Sensors (INA220/INA226)
- **Module**: USCI_B0
- **Clock Speed**: 100 kHz or 400 kHz (configurable)
- **Pin Assignments**:
  - **SDA**: I2C data line
  - **SCL**: I2C clock line
- **Connected Devices**:
  - INA220/INA226 power sensors (voltage, current, power monitoring)
  - Configurable slave addresses

### I2C PORT 1 (eUSCI_B1)
**Purpose**: General purpose I2C
- **Module**: USCI_B1
- **Clock Speed**: 100 kHz or 400 kHz (configurable)
- **Pin Assignments**:
  - **SDA**: I2C data line
  - **SCL**: I2C clock line

### I2C PORT 2 (eUSCI_B2)
**Purpose**: ISIS Antenna Controller
- **Module**: USCI_B2
- **Clock Speed**: 100 kHz (ISIS_ANTENNA_I2C_CLOCK_HZ)
- **Pin Assignments**:
  - **SDA**: I2C data line
  - **SCL**: I2C clock line
- **Control Pins**:
  - **EN (Enable)**: GPIO_PIN_69 (P9.9)
  - **RDY (Ready)**: GPIO_PIN_62 (P8.6)
- **Connected Devices**:
  - ISIS Antenna UC_A: I2C address 0x31
  - ISIS Antenna UC_B: I2C address 0x32

## UART Interface Pin Assignments

The firmware supports 3 UART ports using the MSP430's eUSCI_A modules:

### UART PORT 0 (eUSCI_A0)
**Purpose**: Debug Logging / System Console
- **Module**: USCI_A0
- **Baudrate**: 115,200 bps
- **Data Format**: 8 data bits, 1 stop bit, no parity
- **Function**: sys_log output for debugging
- **Pin Assignments**:
  - **TX**: UART transmit
  - **RX**: UART receive

### UART PORT 1 (eUSCI_A1)
**Purpose**: General purpose UART
- **Module**: USCI_A1
- **Baudrate**: Configurable
- **Data Format**: 8 data bits, 1 stop bit, no parity
- **Pin Assignments**:
  - **TX**: UART transmit
  - **RX**: UART receive

### UART PORT 2 (eUSCI_A2)
**Purpose**: General purpose UART
- **Module**: USCI_A2
- **Baudrate**: Configurable
- **Data Format**: 8 data bits, 1 stop bit, no parity
- **Pin Assignments**:
  - **TX**: UART transmit
  - **RX**: UART receive

## ADC Pin Assignments

### Temperature Sensor
- **Interface**: 12-bit ADC
- **Purpose**: System temperature monitoring
- **Resolution**: 12-bit (0-4095)
- **Conversion**: ADC value to temperature in °C

## GPIO Pin Assignments by Function

### Radio Module (Si446x/SX127x)

| Function | GPIO Pin | Physical Port | Description |
|----------|----------|---------------|-------------|
| SPI CLK | GPIO_PIN_9 | P2.1 | SPI clock for radio communication |
| SPI MOSI | GPIO_PIN_10 | P2.2 | SPI master out, slave in |
| SPI MISO | GPIO_PIN_11 | P2.3 | SPI master in, slave out |
| Chip Select | GPIO_PIN_8 | P2.0 | Active-low chip select for radio |
| SX127x RESET | GPIO_PIN_16 | P3.0 | Hardware reset for SX127x (if used) |
| SX127x nIRQ | GPIO_PIN_17 | P3.1 | Interrupt request from SX127x (if used) |

**Configuration**:
- SPI PORT 3 (eUSCI_A1)
- SPI Mode: Varies by radio IC
- Clock Speed: Configurable
- Chip Select: Active low, controlled via GPIO_PIN_8

### Antenna Controller (ISIS)

| Function | GPIO Pin | Physical Port | Description |
|----------|----------|---------------|-------------|
| I2C SDA | TBD | TBD | I2C data line |
| I2C SCL | TBD | TBD | I2C clock line |
| Enable | GPIO_PIN_69 | P9.9 | Antenna controller enable signal |
| Ready | GPIO_PIN_62 | P8.6 | Ready signal from antenna controller |

**Configuration**:
- I2C PORT 2 (eUSCI_B2)
- Clock Speed: 100 kHz
- Slave Address UC_A: 0x31
- Slave Address UC_B: 0x32
- 4 independent antenna deployment elements

### OBDH Interface

| Function | GPIO Pin | Physical Port | Description |
|----------|----------|---------------|-------------|
| SPI CLK | GPIO_PIN_61 | P9.1 | SPI clock (slave mode) |
| SPI MOSI | GPIO_PIN_62 | P9.2 | Data from OBDH master |
| SPI MISO | GPIO_PIN_63 | P9.3 | Data to OBDH master |
| CS | GPIO_PIN_66 | P9.2 | Chip select from OBDH master |
| Enable | GPIO_PIN_69 | P9.9 | OBDH interface enable |
| Ready | GPIO_PIN_62 | P8.6 | Ready signal to OBDH master |

**Configuration**:
- SPI Slave Mode (passive receiver)
- CMDPR Protocol
- Max packet size: 220 bytes
- Handles commands: READ_PARAM, WRITE_PARAM, TRANSMIT_PACKET, READ_FIRST_PACKET

### Watchdog Timer (TPS382x)

| Function | GPIO Pin | Physical Port | Description |
|----------|----------|---------------|-------------|
| Manual Reset (MR) | Configurable | TBD | Manual reset pin, initialized high to prevent accidental resets |

**Configuration**:
- Must be initialized as output with high state
- Requires periodic toggling to prevent system reset
- Controlled by watchdog_reset task (1000 ms period)

### Status LEDs

| LED Function | GPIO Pin | Physical Port | Description |
|--------------|----------|---------------|-------------|
| LED_SYSTEM | TBD | TBD | System status indicator |
| LED_FAULT | TBD | TBD | Fault/error indicator |
| LED_DOWNLINK | TBD | TBD | TX activity indicator (toggles during transmission) |
| LED_UPLINK | TBD | TBD | RX activity indicator (toggles during reception) |

**Behavior**:
- **LED_DOWNLINK**: Set during radio transmission, cleared after TX complete
- **LED_UPLINK**: Set during radio reception
- **LED_SYSTEM**: General system status
- **LED_FAULT**: Error condition indicator

### Power Sensors (INA220/INA226)

| Function | GPIO Pin | Physical Port | Description |
|----------|----------|---------------|-------------|
| I2C SDA | TBD | TBD | I2C data line |
| I2C SCL | TBD | TBD | I2C clock line |

**Configuration**:
- I2C PORT 0 (eUSCI_B0)
- Clock Speed: 100 kHz or 400 kHz
- Measures: Voltage (mV), Current (mA), Power (mW)
- High-precision monitoring

## Pin Configuration Summary Table

### Port 1 (P1.0 - P1.7)

| Pin | GPIO | Function | Direction | Notes |
|-----|------|----------|-----------|-------|
| P1.0 | GPIO_PIN_0 | TBD | TBD | |
| P1.1 | GPIO_PIN_1 | TBD | TBD | |
| P1.2 | GPIO_PIN_2 | TBD | TBD | |
| P1.3 | GPIO_PIN_3 | TBD | TBD | |
| P1.4 | GPIO_PIN_4 | TBD | TBD | |
| P1.5 | GPIO_PIN_5 | TBD | TBD | |
| P1.6 | GPIO_PIN_6 | TBD | TBD | |
| P1.7 | GPIO_PIN_7 | TBD | TBD | |

### Port 2 (P2.0 - P2.7)

| Pin | GPIO | Function | Direction | Notes |
|-----|------|----------|-----------|-------|
| P2.0 | GPIO_PIN_8 | Radio CS / SPI0 CLK | Output | Radio chip select (SPI3 CS), or SPI0 clock |
| P2.1 | GPIO_PIN_9 | SPI3 CLK | Peripheral | Radio SPI clock |
| P2.2 | GPIO_PIN_10 | SPI3 MOSI | Peripheral | Radio SPI data out |
| P2.3 | GPIO_PIN_11 | SPI3 MISO | Peripheral | Radio SPI data in |
| P2.4 | GPIO_PIN_12 | SPI0 MOSI | Peripheral | SPI0 data out |
| P2.5 | GPIO_PIN_13 | SPI0 MISO | Peripheral | SPI0 data in |
| P2.6 | GPIO_PIN_14 | TBD | TBD | |
| P2.7 | GPIO_PIN_15 | TBD | TBD | |

### Port 3 (P3.0 - P3.7)

| Pin | GPIO | Function | Direction | Notes |
|-----|------|----------|-----------|-------|
| P3.0 | GPIO_PIN_16 | SX127x RESET | Output | SX127x hardware reset (if SX127x radio used) |
| P3.1 | GPIO_PIN_17 | SX127x nIRQ | Input | SX127x interrupt (if SX127x radio used) |
| P3.2 | GPIO_PIN_18 | TBD | TBD | |
| P3.3 | GPIO_PIN_19 | TBD | TBD | |
| P3.4 | GPIO_PIN_20 | TBD | TBD | |
| P3.5 | GPIO_PIN_21 | TBD | TBD | |
| P3.6 | GPIO_PIN_22 | TBD | TBD | |
| P3.7 | GPIO_PIN_23 | TBD | TBD | |

### Port 4 (P4.0 - P4.7)

| Pin | GPIO | Function | Direction | Notes |
|-----|------|----------|-----------|-------|
| P4.0 | GPIO_PIN_24 | TBD | TBD | |
| P4.1 | GPIO_PIN_25 | TBD | TBD | |
| P4.2 | GPIO_PIN_26 | TBD | TBD | |
| P4.3 | GPIO_PIN_27 | TBD | TBD | |
| P4.4 | GPIO_PIN_28 | TBD | TBD | |
| P4.5 | GPIO_PIN_29 | TBD | TBD | |
| P4.6 | GPIO_PIN_30 | TBD | TBD | |
| P4.7 | GPIO_PIN_31 | TBD | TBD | |

### Port 5 (P5.0 - P5.7)

| Pin | GPIO | Function | Direction | Notes |
|-----|------|----------|-----------|-------|
| P5.0 | GPIO_PIN_32 | TBD | TBD | |
| P5.1 | GPIO_PIN_33 | TBD | TBD | |
| P5.2 | GPIO_PIN_34 | TBD | TBD | |
| P5.3 | GPIO_PIN_35 | TBD | TBD | |
| P5.4 | GPIO_PIN_36 | TBD | TBD | |
| P5.5 | GPIO_PIN_37 | TBD | TBD | |
| P5.6 | GPIO_PIN_38 | TBD | TBD | |
| P5.7 | GPIO_PIN_39 | TBD | TBD | |

### Port 6 (P6.0 - P6.7)

| Pin | GPIO | Function | Direction | Notes |
|-----|------|----------|-----------|-------|
| P6.0 | GPIO_PIN_40 | TBD | TBD | |
| P6.1 | GPIO_PIN_41 | TBD | TBD | |
| P6.2 | GPIO_PIN_42 | TBD | TBD | |
| P6.3 | GPIO_PIN_43 | TBD | TBD | |
| P6.4 | GPIO_PIN_44 | TBD | TBD | |
| P6.5 | GPIO_PIN_45 | TBD | TBD | |
| P6.6 | GPIO_PIN_46 | TBD | TBD | |
| P6.7 | GPIO_PIN_47 | TBD | TBD | |

### Port 7 (P7.2 - P7.7)

| Pin | GPIO | Function | Direction | Notes |
|-----|------|----------|-----------|-------|
| P7.2 | GPIO_PIN_48 | TBD | TBD | |
| P7.3 | GPIO_PIN_49 | TBD | TBD | |
| P7.4 | GPIO_PIN_50 | TBD | TBD | |
| P7.5 | GPIO_PIN_51 | TBD | TBD | |
| P7.6 | GPIO_PIN_52 | TBD | TBD | |
| P7.7 | GPIO_PIN_53 | TBD | TBD | |

### Port 8 (P8.0 - P8.5)

| Pin | GPIO | Function | Direction | Notes |
|-----|------|----------|-----------|-------|
| P8.0 | GPIO_PIN_54 | TBD | TBD | |
| P8.1 | GPIO_PIN_55 | SPI1/SPI4 CLK | Peripheral | Shared clock line for SPI1 and SPI4 |
| P8.2 | GPIO_PIN_56 | SPI1 MOSI | Peripheral | SPI1 data out |
| P8.3 | GPIO_PIN_57 | SPI1 MISO | Peripheral | SPI1 data in |
| P8.4 | GPIO_PIN_58 | TBD | TBD | |
| P8.5 | GPIO_PIN_59 | SPI4 MOSI | Peripheral | SPI4 data out |
| P8.6 | GPIO_PIN_60 | SPI4 MISO / Ready | Peripheral/Output | SPI4 data in or Ready signal |

### Port 9/J (P9.0 - P9.9)

| Pin | GPIO | Function | Direction | Notes |
|-----|------|----------|-----------|-------|
| P9.0 | GPIO_PIN_60 | TBD | TBD | |
| P9.1 | GPIO_PIN_61 | SPI2/SPI5 CLK | Peripheral | Shared clock line for SPI2 and SPI5 |
| P9.2 | GPIO_PIN_62 | SPI2 MOSI / Ready | Peripheral/Output | SPI2 data out or Ready signal |
| P9.3 | GPIO_PIN_63 | SPI2 MISO | Peripheral | SPI2 data in |
| P9.4 | GPIO_PIN_64 | TBD | TBD | |
| P9.5 | GPIO_PIN_65 | SPI5 MOSI | Peripheral | SPI5 data out |
| P9.6 | GPIO_PIN_66 | SPI5 MISO / CS2 | Peripheral/Output | SPI5 data in or chip select |
| P9.7 | GPIO_PIN_67 | TBD | TBD | |
| P9.8 | GPIO_PIN_68 | TBD | TBD | |
| P9.9 | GPIO_PIN_69 | Enable Signal | Output | Enable signal for Antenna/OBDH I2C |

## Critical GPIO Pins

### Shared Control Pins
Some GPIO pins serve multiple purposes or are shared between devices:

- **GPIO_PIN_69 (P9.9)**: Enable signal for both ISIS Antenna and OBDH I2C interface
- **GPIO_PIN_62 (P8.6)**: Ready signal, shared between interfaces
- **GPIO_PIN_66 (P9.2)**: Can function as SPI CS or part of SPI data line
- **GPIO_PIN_8 (P2.0)**: Radio chip select or SPI0 clock

### Initialization Requirements

1. **Watchdog MR Pin**: Must be initialized as output with HIGH state before any other initialization to prevent accidental resets during startup

2. **SPI Chip Select Pins**: All CS pins should be initialized HIGH (inactive) before SPI peripherals are configured

3. **I2C Enable Pins**: GPIO_PIN_69 should be properly configured based on which I2C device is active

## Clock System Pin Assignments

### External Oscillators

- **MCLK**: 32 MHz (main clock)
- **SMCLK**: 32 MHz (subsystem clock)
- **ACLK**: 32.768 kHz (auxiliary clock from external crystal)

## Pin Usage Guidelines

1. **Never modify peripheral pins directly**: Use the GPIO driver or HAL functions for pin configuration

2. **Check port initialization status**: Before using any SPI/I2C/UART port, verify it has been initialized

3. **Respect pin multiplexing**: Some MSP430 pins can serve multiple functions. Ensure proper peripheral function selection using `GPIO_setAsPeripheralModuleFunctionInputPin()`

4. **CS pin management**: Always set chip select pins HIGH (inactive) after initializing the corresponding GPIO pin

5. **Watchdog pin**: The TPS382x MR pin must be initialized early in the boot sequence to prevent unwanted resets

## Reference Files

- GPIO Driver: `/firmware/drivers/gpio/gpio.c`, `/firmware/drivers/gpio/gpio.h`
- SPI Driver: `/firmware/drivers/spi/spi.c`, `/firmware/drivers/spi/spi.h`
- I2C Driver: `/firmware/drivers/i2c/i2c.c`, `/firmware/drivers/i2c/i2c.h`
- UART Driver: `/firmware/drivers/uart/uart.c`, `/firmware/drivers/uart/uart.h`
- Configuration: `/firmware/config/config.h`
- MSP430 HAL: `/firmware/hal/driverlib/`

## Notes

1. Some pin assignments marked as "TBD" require hardware schematic verification or are not explicitly configured in the current firmware version

2. Pin multiplexing on the MSP430 allows certain pins to serve multiple peripheral functions. The actual function is determined by peripheral module selection registers

3. All GPIO pins support interrupt functionality through the MSP430 port interrupt system (not all interrupts are currently utilized in the firmware)

4. The firmware uses a hardware abstraction layer that isolates application code from direct hardware register access, improving portability and maintainability
