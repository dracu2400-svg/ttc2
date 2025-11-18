# STM32L476RG Pin Mapping for TTC 2.0

This document describes the pin mapping from the abstract GPIO pin numbering (GPIO_PIN_0 to GPIO_PIN_69) used in the TTC 2.0 firmware to the physical STM32L476RG GPIO pins.

## Overview

The TTC 2.0 firmware uses an abstract pin numbering system (GPIO_PIN_0 through GPIO_PIN_69) to maintain hardware abstraction. This allows the same driver code to work across different microcontrollers by simply changing the pin mapping.

### Original MSP430F6659 Mapping

The firmware was originally designed for the MSP430F6659, which has multiple GPIO ports (P1-P11). The abstract pins were mapped sequentially across these ports.

### STM32L476RG Mapping

The STM32L476RG has GPIO ports A through H. The mapping below assigns abstract pins to STM32 GPIO pins in a logical sequence.

## Pin Mapping Table

| Abstract Pin | STM32 GPIO | Port | Pin | Notes |
|-------------|------------|------|-----|-------|
| GPIO_PIN_0  | PA0        | A    | 0   |       |
| GPIO_PIN_1  | PA1        | A    | 1   |       |
| GPIO_PIN_2  | PA2        | A    | 2   | USART2_TX (optional AF) |
| GPIO_PIN_3  | PA3        | A    | 3   | USART2_RX (optional AF) |
| GPIO_PIN_4  | PA4        | A    | 4   | SPI1_NSS (optional AF) |
| GPIO_PIN_5  | PA5        | A    | 5   | SPI1_SCK (optional AF) |
| GPIO_PIN_6  | PA6        | A    | 6   | SPI1_MISO (optional AF) |
| GPIO_PIN_7  | PA7        | A    | 7   | SPI1_MOSI (optional AF) |
| GPIO_PIN_8  | PA8        | A    | 8   |       |
| GPIO_PIN_9  | PA9        | A    | 9   | USART1_TX (optional AF) |
| GPIO_PIN_10 | PA10       | A    | 10  | USART1_RX (optional AF) |
| GPIO_PIN_11 | PA11       | A    | 11  | USB_DM (optional AF) |
| GPIO_PIN_12 | PA12       | A    | 12  | USB_DP (optional AF) |
| GPIO_PIN_13 | PA13       | A    | 13  | SWDIO (Debug) |
| GPIO_PIN_14 | PA14       | A    | 14  | SWCLK (Debug) |
| GPIO_PIN_15 | PA15       | A    | 15  |       |
| GPIO_PIN_16 | PB0        | B    | 0   |       |
| GPIO_PIN_17 | PB1        | B    | 1   |       |
| GPIO_PIN_18 | PB2        | B    | 2   |       |
| GPIO_PIN_19 | PB3        | B    | 3   | SWO (Debug) |
| GPIO_PIN_20 | PB4        | B    | 4   |       |
| GPIO_PIN_21 | PB5        | B    | 5   |       |
| GPIO_PIN_22 | PB6        | B    | 6   | I2C1_SCL (optional AF) |
| GPIO_PIN_23 | PB7        | B    | 7   | I2C1_SDA (optional AF) |
| GPIO_PIN_24 | PB8        | B    | 8   |       |
| GPIO_PIN_25 | PB9        | B    | 9   |       |
| GPIO_PIN_26 | PB10       | B    | 10  | I2C2_SCL (optional AF) |
| GPIO_PIN_27 | PB11       | B    | 11  | I2C2_SDA (optional AF) |
| GPIO_PIN_28 | PB12       | B    | 12  | SPI2_NSS (optional AF) |
| GPIO_PIN_29 | PB13       | B    | 13  | SPI2_SCK (optional AF) |
| GPIO_PIN_30 | PB14       | B    | 14  | SPI2_MISO (optional AF) |
| GPIO_PIN_31 | PB15       | B    | 15  | SPI2_MOSI (optional AF) |
| GPIO_PIN_32 | PC0        | C    | 0   | ADC1_IN1 (optional AF) |
| GPIO_PIN_33 | PC1        | C    | 1   | ADC1_IN2 (optional AF) |
| GPIO_PIN_34 | PC2        | C    | 2   | HW Version Bit 0 |
| GPIO_PIN_35 | PC3        | C    | 3   | HW Version Bit 1 |
| GPIO_PIN_36 | PC4        | C    | 4   | ADC1_IN13 (optional AF) |
| GPIO_PIN_37 | PC5        | C    | 5   | ADC1_IN14 (optional AF) |
| GPIO_PIN_38 | PC6        | C    | 6   |       |
| GPIO_PIN_39 | PC7        | C    | 7   |       |
| GPIO_PIN_40 | PC8        | C    | 8   |       |
| GPIO_PIN_41 | PC9        | C    | 9   |       |
| GPIO_PIN_42 | PC10       | C    | 10  | SPI3_SCK (optional AF) |
| GPIO_PIN_43 | PC11       | C    | 11  | SPI3_MISO (optional AF) |
| GPIO_PIN_44 | PC12       | C    | 12  | SPI3_MOSI (optional AF) |
| GPIO_PIN_45 | PC13       | C    | 13  | User Button (optional) |
| GPIO_PIN_46 | PC14       | C    | 14  | OSC32_IN (optional) |
| GPIO_PIN_47 | PC15       | C    | 15  | OSC32_OUT (optional) |
| GPIO_PIN_48 | PD0        | D    | 0   |       |
| GPIO_PIN_49 | PD1        | D    | 1   |       |
| GPIO_PIN_50 | PD2        | D    | 2   |       |
| GPIO_PIN_51 | PD3        | D    | 3   |       |
| GPIO_PIN_52 | PD4        | D    | 4   |       |
| GPIO_PIN_53 | PD5        | D    | 5   |       |
| GPIO_PIN_54 | PD6        | D    | 6   |       |
| GPIO_PIN_55 | PD7        | D    | 7   |       |
| GPIO_PIN_56 | PD8        | D    | 8   |       |
| GPIO_PIN_57 | PD9        | D    | 9   |       |
| GPIO_PIN_58 | PD10       | D    | 10  |       |
| GPIO_PIN_59 | PD11       | D    | 11  |       |
| GPIO_PIN_60 | PD12       | D    | 12  |       |
| GPIO_PIN_61 | PD13       | D    | 13  |       |
| GPIO_PIN_62 | PD14       | D    | 14  |       |
| GPIO_PIN_63 | PD15       | D    | 15  |       |
| GPIO_PIN_64 | PE0        | E    | 0   |       |
| GPIO_PIN_65 | PE1        | E    | 1   |       |
| GPIO_PIN_66 | PE2        | E    | 2   |       |
| GPIO_PIN_67 | PE3        | E    | 3   |       |
| GPIO_PIN_68 | PE4        | E    | 4   |       |
| GPIO_PIN_69 | PE5        | E    | 5   |       |

## Special Function Assignments

### Debug Interface
- **PA13**: SWDIO (Serial Wire Debug I/O)
- **PA14**: SWCLK (Serial Wire Clock)
- **PB3**: SWO (Serial Wire Output) - Optional

### SPI Interfaces

#### SPI1 (Default mapping for Radio Interface)
- **PA4**: NSS (Chip Select)
- **PA5**: SCK (Clock)
- **PA6**: MISO (Master In Slave Out)
- **PA7**: MOSI (Master Out Slave In)

#### SPI2
- **PB12**: NSS
- **PB13**: SCK
- **PB14**: MISO
- **PB15**: MOSI

#### SPI3
- **PC10**: SCK (alternate)
- **PC11**: MISO (alternate)
- **PC12**: MOSI (alternate)

### I2C Interfaces

#### I2C1
- **PB6**: SCL (Clock)
- **PB7**: SDA (Data)

#### I2C2
- **PB10**: SCL (Clock)
- **PB11**: SDA (Data)

### UART/USART Interfaces

#### USART1
- **PA9**: TX (Transmit)
- **PA10**: RX (Receive)

#### USART2
- **PA2**: TX (Transmit)
- **PA3**: RX (Receive)

### ADC Channels
- **PC0**: ADC1_IN1
- **PC1**: ADC1_IN2
- **PC4**: ADC1_IN13
- **PC5**: ADC1_IN14

### Hardware Version Detection
- **PC2**: Hardware Version Bit 0
- **PC3**: Hardware Version Bit 1

## Implementation Notes

### 1. Alternate Functions
Many STM32 pins can serve multiple functions through the Alternate Function (AF) mechanism. The pin mapping above shows suggested AF assignments in the "Notes" column. To use these functions:
- Configure the GPIO in alternate function mode
- Select the appropriate AF number (AF0-AF15) using GPIO_AFR registers
- Refer to STM32L476RG datasheet Table 17 for complete AF mapping

### 2. 5V Tolerance
Not all STM32L476RG pins are 5V tolerant. Pins that need 5V tolerance should be checked against the datasheet. Most GPIO pins support 3.3V logic only.

### 3. Maximum Current
- Standard GPIO pins: 25 mA max per pin
- Total current for all GPIOs: 120 mA max
- For high-current applications, use external drivers

### 4. Pull-up/Pull-down Resistors
All STM32L476RG GPIO pins have configurable internal pull-up and pull-down resistors (typically 40kΩ). These can be enabled via the GPIO_PUPDR register.

### 5. Speed Configuration
STM32 GPIO pins support multiple output speed settings:
- Low speed (2 MHz)
- Medium speed (10 MHz)
- High speed (50 MHz)
- Very high speed (100 MHz)

Configure via GPIO_OSPEEDR register based on application requirements.

## Porting Considerations

When porting from MSP430F6659 to STM32L476RG:

1. **Port Count**: MSP430 has ports P1-P11, STM32 has ports A-H
2. **Pin Count**: MSP430F6659 has more GPIO pins than STM32L476RG (100-pin vs 64-pin LQFP)
3. **Voltage Levels**: Both operate at 3.3V nominal
4. **Peripheral Mapping**: SPI, I2C, UART pins need to be remapped according to STM32 AF table
5. **Interrupt Capability**: All STM32 GPIO pins can generate interrupts via EXTI controller

## References

- STM32L476RG Datasheet: DS10198
- STM32L476RG Reference Manual: RM0351
- STM32L4 HAL Driver Documentation
- TTC 2.0 Schematic (for signal assignments)

## Revision History

| Version | Date       | Author | Description |
|---------|------------|--------|-------------|
| 1.0     | 2024-11-18 | Port Team | Initial STM32L476RG pin mapping |
