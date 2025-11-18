# TTC 2.0 STM32L476RG Pin Mapping Documentation

## Document Information

- **Version**: 2.0 (STM32L476RG Port)
- **Date**: 2025
- **Author**: TTC 2.0 Development Team
- **MCU**: STM32L476RG LQFP64 Package

---

## Table of Contents

1. [Overview](#overview)
2. [Pin Mapping Strategy](#pin-mapping-strategy)
3. [Complete Pin Mapping Table](#complete-pin-mapping-table)
4. [Peripheral Assignments](#peripheral-assignments)
5. [GPIO Abstract Mapping](#gpio-abstract-mapping)
6. [Schematic Recommendations](#schematic-recommendations)

---

## 1. Overview

### 1.1 STM32L476RG Package

- **Package**: LQFP64 (10×10 mm, 0.5 mm pitch)
- **Total Pins**: 64
- **GPIO Pins**: ~50 available
- **Analog Pins**: 16 (ADC1/2/3)
- **5V Tolerant**: Most I/O pins

### 1.2 Pin Categories

| Category | Quantity | Purpose |
|----------|----------|---------|
| Power (VDD/VSS) | 13 | Power supply and ground |
| Boot/Reset | 2 | NRST, BOOT0 |
| Oscillators | 4 | HSE (PH0, PH1), LSE (PC14, PC15) |
| Debug (SWD) | 2 | SWDIO (PA13), SWCLK (PA14) |
| USB (optional) | 2 | USB_DM (PA11), USB_DP (PA12) |
| GPIO | ~50 | Configurable I/O pins |

---

## 2. Pin Mapping Strategy

### 2.1 Abstract to Physical Mapping

The firmware uses **abstract pin numbering** (GPIO_PIN_0 to GPIO_PIN_69) that maps to STM32 GPIO ports:

| Abstract Range | STM32 Port | Physical Pins |
|----------------|------------|---------------|
| GPIO_PIN_0-15 | GPIOA | PA0-PA15 |
| GPIO_PIN_16-31 | GPIOB | PB0-PB15 |
| GPIO_PIN_32-47 | GPIOC | PC0-PC15 |
| GPIO_PIN_48-63 | GPIOD | PD0-PD15 (limited) |
| GPIO_PIN_64-69 | GPIOE | PE0-PE5 |

### 2.2 Mapping Example

```c
/* Abstract pin number */
#define RADIO_CS_PIN    GPIO_PIN_22

/* Translates to */
GPIOB, GPIO_PIN_6  /* PB6 in STM32 HAL */
```

---

## 3. Complete Pin Mapping Table

### 3.1 GPIOA (GPIO_PIN_0-15)

| Abstract Pin | STM32 Pin | Pin# | Function | TTC 2.0 Assignment |
|-------------|-----------|------|----------|-------------------|
| GPIO_PIN_0 | PA0 | 14 | ADC1_IN5 / TIM2_CH1 | General Purpose |
| GPIO_PIN_1 | PA1 | 15 | ADC1_IN6 / TIM2_CH2 | General Purpose |
| GPIO_PIN_2 | PA2 | 16 | USART2_TX / ADC1_IN7 | **OBDH UART TX** |
| GPIO_PIN_3 | PA3 | 17 | USART2_RX / ADC1_IN8 | **OBDH UART RX** |
| GPIO_PIN_4 | PA4 | 20 | SPI1_NSS / ADC1_IN9 | General Purpose |
| GPIO_PIN_5 | PA5 | 21 | SPI1_SCK / ADC1_IN10 | **Radio SPI SCK** |
| GPIO_PIN_6 | PA6 | 22 | SPI1_MISO / ADC1_IN11 | **Radio SPI MISO** |
| GPIO_PIN_7 | PA7 | 23 | SPI1_MOSI / ADC1_IN12 | **Radio SPI MOSI** |
| GPIO_PIN_8 | PA8 | 29 | MCO / TIM1_CH1 | General Purpose |
| GPIO_PIN_9 | PA9 | 30 | USART1_TX / TIM1_CH2 | **Debug UART TX** |
| GPIO_PIN_10 | PA10 | 31 | USART1_RX / TIM1_CH3 | **Debug UART RX** |
| GPIO_PIN_11 | PA11 | 32 | USB_DM / CAN1_RX | USB (optional) |
| GPIO_PIN_12 | PA12 | 33 | USB_DP / CAN1_TX | USB (optional) |
| GPIO_PIN_13 | PA13 | 34 | **SWDIO** | **Debug Interface** |
| GPIO_PIN_14 | PA14 | 37 | **SWCLK** | **Debug Interface** |
| GPIO_PIN_15 | PA15 | 38 | SPI1_NSS / TIM2_CH1 | General Purpose |

### 3.2 GPIOB (GPIO_PIN_16-31)

| Abstract Pin | STM32 Pin | Pin# | Function | TTC 2.0 Assignment |
|-------------|-----------|------|----------|-------------------|
| GPIO_PIN_16 | PB0 | 18 | ADC1_IN15 / TIM3_CH3 | General Purpose |
| GPIO_PIN_17 | PB1 | 19 | ADC1_IN16 / TIM3_CH4 | General Purpose |
| GPIO_PIN_18 | PB2 | 20 | - | **LED_FAULT** or General |
| GPIO_PIN_19 | PB3 | 39 | SPI1_SCK / TIM2_CH2 | General Purpose |
| GPIO_PIN_20 | PB4 | 40 | SPI1_MISO / TIM3_CH1 | **Radio SDN** (Shutdown) |
| GPIO_PIN_21 | PB5 | 41 | SPI1_MOSI / TIM3_CH2 | **Radio NIRQ** (Interrupt) |
| GPIO_PIN_22 | PB6 | 42 | I2C1_SCL / USART1_TX | **Radio SPI CS** |
| GPIO_PIN_23 | PB7 | 43 | I2C1_SDA / USART1_RX | General Purpose |
| GPIO_PIN_24 | PB8 | 45 | I2C1_SCL / TIM4_CH3 | **I2C1 SCL** (EPS/Power Mon) |
| GPIO_PIN_25 | PB9 | 46 | I2C1_SDA / TIM4_CH4 | **I2C1 SDA** (EPS/Power Mon) |
| GPIO_PIN_26 | PB10 | 21 | I2C2_SCL / USART3_TX | **I2C2 SCL** or USART3 TX |
| GPIO_PIN_27 | PB11 | 22 | I2C2_SDA / USART3_RX | **I2C2 SDA** or USART3 RX |
| GPIO_PIN_28 | PB12 | 25 | SPI2_NSS / TIM1_BKIN | **LED_SYSTEM** or SPI2 CS |
| GPIO_PIN_29 | PB13 | 26 | SPI2_SCK / TIM1_CH1N | **LED_UPLINK** or SPI2 SCK |
| GPIO_PIN_30 | PB14 | 27 | SPI2_MISO / TIM1_CH2N | **LED_DOWNLINK** or SPI2 MISO |
| GPIO_PIN_31 | PB15 | 28 | SPI2_MOSI / TIM1_CH3N | General Purpose / SPI2 MOSI |

### 3.3 GPIOC (GPIO_PIN_32-47)

| Abstract Pin | STM32 Pin | Pin# | Function | TTC 2.0 Assignment |
|-------------|-----------|------|----------|-------------------|
| GPIO_PIN_32 | PC0 | 8 | ADC1_IN1 | **Temperature Sensor ADC** |
| GPIO_PIN_33 | PC1 | 9 | ADC1_IN2 | General Purpose / ADC |
| GPIO_PIN_34 | PC2 | 10 | ADC1_IN3 | General Purpose / ADC |
| GPIO_PIN_35 | PC3 | 11 | ADC1_IN4 | General Purpose / ADC |
| GPIO_PIN_36 | PC4 | 24 | ADC1_IN13 | General Purpose / ADC |
| GPIO_PIN_37 | PC5 | 25 | ADC1_IN14 | General Purpose / ADC |
| GPIO_PIN_38 | PC6 | 37 | TIM3_CH1 | General Purpose |
| GPIO_PIN_39 | PC7 | 38 | TIM3_CH2 | General Purpose |
| GPIO_PIN_40 | PC8 | 39 | TIM3_CH3 | General Purpose |
| GPIO_PIN_41 | PC9 | 40 | TIM3_CH4 | General Purpose |
| GPIO_PIN_42 | PC10 | 51 | SPI3_SCK / USART3_TX | SPI3 or USART3 |
| GPIO_PIN_43 | PC11 | 52 | SPI3_MISO / USART3_RX | SPI3 or USART3 |
| GPIO_PIN_44 | PC12 | 53 | SPI3_MOSI | SPI3 MOSI |
| GPIO_PIN_45 | PC13 | 2 | WKUP2 / RTC_OUT | **External Watchdog MR** |
| GPIO_PIN_46 | PC14 | 3 | **OSC32_IN** | **32.768 kHz Crystal** |
| GPIO_PIN_47 | PC15 | 4 | **OSC32_OUT** | **32.768 kHz Crystal** |

### 3.4 GPIOD (GPIO_PIN_48-63)

| Abstract Pin | STM32 Pin | Pin# | Function | TTC 2.0 Assignment |
|-------------|-----------|------|----------|-------------------|
| GPIO_PIN_48 | PD0 | - | - | **Not available LQFP64** |
| GPIO_PIN_49 | PD1 | - | - | **Not available LQFP64** |
| GPIO_PIN_50 | PD2 | 54 | TIM3_ETR | **External Watchdog WDI** |
| GPIO_PIN_51-63 | PD3-PD15 | - | - | **Not available LQFP64** |

### 3.5 GPIOE (GPIO_PIN_64-69)

| Abstract Pin | STM32 Pin | Pin# | Function | TTC 2.0 Assignment |
|-------------|-----------|------|----------|-------------------|
| GPIO_PIN_64 | PE0 | 2 | TIM4_ETR | General Purpose |
| GPIO_PIN_65 | PE1 | 3 | - | General Purpose |
| GPIO_PIN_66 | PE2 | 4 | - | General Purpose |
| GPIO_PIN_67 | PE3 | 5 | - | General Purpose |
| GPIO_PIN_68 | PE4 | 6 | - | General Purpose |
| GPIO_PIN_69 | PE5 | - | - | **Not available LQFP64** |

---

## 4. Peripheral Assignments

### 4.1 UART/USART

| Peripheral | TX Pin | RX Pin | Baud | Purpose |
|------------|--------|--------|------|---------|
| **USART1** | PA9 (GPIO_PIN_9) | PA10 (GPIO_PIN_10) | 115200 | Debug Console |
| **USART2** | PA2 (GPIO_PIN_2) | PA3 (GPIO_PIN_3) | 115200 | OBDH Interface |
| **USART3** | PB10 (GPIO_PIN_26) or PC10 (GPIO_PIN_42) | PB11 (GPIO_PIN_27) or PC11 (GPIO_PIN_43) | 115200 | EPS Interface (alt) |

### 4.2 SPI

| Peripheral | SCK | MISO | MOSI | CS | Purpose |
|------------|-----|------|------|----|---------|
| **SPI1** | PA5 (GPIO_PIN_5) | PA6 (GPIO_PIN_6) | PA7 (GPIO_PIN_7) | PB6 (GPIO_PIN_22) | Radio (Si446x) |
| **SPI2** | PB13 (GPIO_PIN_29) | PB14 (GPIO_PIN_30) | PB15 (GPIO_PIN_31) | PB12 (GPIO_PIN_28) | External SPI (optional) |
| **SPI3** | PC10 (GPIO_PIN_42) | PC11 (GPIO_PIN_43) | PC12 (GPIO_PIN_44) | Software | Flash Memory (optional) |

### 4.3 I2C

| Peripheral | SCL | SDA | Speed | Purpose |
|------------|-----|-----|-------|---------|
| **I2C1** | PB8 (GPIO_PIN_24) | PB9 (GPIO_PIN_25) | 100 kHz | EPS + Power Monitor |
| **I2C2** | PB10 (GPIO_PIN_26) | PB11 (GPIO_PIN_27) | 100 kHz | Antenna Interface |
| **I2C3** | PC0 (GPIO_PIN_32) | PC1 (GPIO_PIN_33) | 100 kHz | Reserved |

### 4.4 ADC

| Channel | Pin | GPIO_PIN | Purpose |
|---------|-----|----------|---------|
| **ADC1_IN1** | PC0 | GPIO_PIN_32 | Temperature Sensor (TMP36) |
| **ADC1_IN2** | PC1 | GPIO_PIN_33 | Reserved |
| **ADC1_IN3** | PC2 | GPIO_PIN_34 | Reserved |
| **ADC1_IN4** | PC3 | GPIO_PIN_35 | Reserved |

### 4.5 Timers

| Timer | Channels | Pins | Purpose |
|-------|----------|------|---------|
| **TIM2** | CH1-CH4 | PA0, PA1, PA2, PA3 | General Purpose |
| **TIM3** | CH1-CH4 | PB4, PB5, PC6-PC9 | PWM / General |
| **TIM4** | CH3-CH4 | PB8, PB9 | Reserved |
| **TIM6** | - | - | FreeRTOS SysTick |

### 4.6 GPIO (LEDs and Control)

| Signal | Pin | GPIO_PIN | Direction | Purpose |
|--------|-----|----------|-----------|---------|
| LED_SYSTEM | PB12 | GPIO_PIN_28 | Output | System status LED |
| LED_UPLINK | PB13 | GPIO_PIN_29 | Output | Uplink activity LED |
| LED_DOWNLINK | PB14 | GPIO_PIN_30 | Output | Downlink activity LED |
| LED_FAULT | PB2 | GPIO_PIN_18 | Output | Fault indicator LED |
| RADIO_SDN | PB4 | GPIO_PIN_20 | Output | Radio shutdown control |
| RADIO_NIRQ | PB5 | GPIO_PIN_21 | Input | Radio interrupt (active low) |
| RADIO_CS | PB6 | GPIO_PIN_22 | Output | Radio SPI chip select |
| WDT_MR | PC13 | GPIO_PIN_45 | Output | External watchdog manual reset |
| WDT_WDI | PD2 | GPIO_PIN_50 | Output | External watchdog kick |

---

## 5. GPIO Abstract Mapping

### 5.1 Port A Mapping

```c
/* GPIO_PIN_0-15 → GPIOA PA0-PA15 */
GPIO_PIN_0  → PA0   (Pin 14)
GPIO_PIN_1  → PA1   (Pin 15)
GPIO_PIN_2  → PA2   (Pin 16) - USART2_TX (OBDH)
GPIO_PIN_3  → PA3   (Pin 17) - USART2_RX (OBDH)
GPIO_PIN_4  → PA4   (Pin 20)
GPIO_PIN_5  → PA5   (Pin 21) - SPI1_SCK (Radio)
GPIO_PIN_6  → PA6   (Pin 22) - SPI1_MISO (Radio)
GPIO_PIN_7  → PA7   (Pin 23) - SPI1_MOSI (Radio)
GPIO_PIN_8  → PA8   (Pin 29)
GPIO_PIN_9  → PA9   (Pin 30) - USART1_TX (Debug)
GPIO_PIN_10 → PA10  (Pin 31) - USART1_RX (Debug)
GPIO_PIN_11 → PA11  (Pin 32) - USB_DM
GPIO_PIN_12 → PA12  (Pin 33) - USB_DP
GPIO_PIN_13 → PA13  (Pin 34) - SWDIO (Debug)
GPIO_PIN_14 → PA14  (Pin 37) - SWCLK (Debug)
GPIO_PIN_15 → PA15  (Pin 38)
```

### 5.2 Port B Mapping

```c
/* GPIO_PIN_16-31 → GPIOB PB0-PB15 */
GPIO_PIN_16 → PB0   (Pin 18)
GPIO_PIN_17 → PB1   (Pin 19)
GPIO_PIN_18 → PB2   (Pin 20) - LED_FAULT
GPIO_PIN_19 → PB3   (Pin 39)
GPIO_PIN_20 → PB4   (Pin 40) - RADIO_SDN
GPIO_PIN_21 → PB5   (Pin 41) - RADIO_NIRQ
GPIO_PIN_22 → PB6   (Pin 42) - RADIO_CS (SPI1_NSS)
GPIO_PIN_23 → PB7   (Pin 43)
GPIO_PIN_24 → PB8   (Pin 45) - I2C1_SCL
GPIO_PIN_25 → PB9   (Pin 46) - I2C1_SDA
GPIO_PIN_26 → PB10  (Pin 21) - I2C2_SCL or USART3_TX
GPIO_PIN_27 → PB11  (Pin 22) - I2C2_SDA or USART3_RX
GPIO_PIN_28 → PB12  (Pin 25) - LED_SYSTEM
GPIO_PIN_29 → PB13  (Pin 26) - LED_UPLINK
GPIO_PIN_30 → PB14  (Pin 27) - LED_DOWNLINK
GPIO_PIN_31 → PB15  (Pin 28)
```

### 5.3 Port C Mapping

```c
/* GPIO_PIN_32-47 → GPIOC PC0-PC15 */
GPIO_PIN_32 → PC0   (Pin 8)  - ADC1_IN1 (Temperature)
GPIO_PIN_33 → PC1   (Pin 9)  - ADC1_IN2
GPIO_PIN_34 → PC2   (Pin 10) - ADC1_IN3
GPIO_PIN_35 → PC3   (Pin 11) - ADC1_IN4
GPIO_PIN_36 → PC4   (Pin 24)
GPIO_PIN_37 → PC5   (Pin 25)
GPIO_PIN_38 → PC6   (Pin 37)
GPIO_PIN_39 → PC7   (Pin 38)
GPIO_PIN_40 → PC8   (Pin 39)
GPIO_PIN_41 → PC9   (Pin 40)
GPIO_PIN_42 → PC10  (Pin 51)
GPIO_PIN_43 → PC11  (Pin 52)
GPIO_PIN_44 → PC12  (Pin 53)
GPIO_PIN_45 → PC13  (Pin 2)  - WDT_MR
GPIO_PIN_46 → PC14  (Pin 3)  - OSC32_IN (32.768 kHz)
GPIO_PIN_47 → PC15  (Pin 4)  - OSC32_OUT (32.768 kHz)
```

---

## 6. Schematic Recommendations

### 6.1 Power Supply

```
VDD Pins: 1, 13, 24, 36, 48, 50, 61, 63
VSS Pins: 12, 23, 35, 47, 49, 62
VDDA Pin: 9 (Analog power)
VSSA Pin: 8 (Analog ground)
VREF+ Pin: 5 (ADC reference)

Recommended decoupling:
- 100nF ceramic capacitor on each VDD pin (close to MCU)
- 10µF tantalum capacitor on VDD (bulk)
- 1µF ceramic on VDDA
- 100nF ceramic on VREF+
```

### 6.2 Clock Configuration

**High-Speed External (HSE)**: 8 MHz
```
PH0 (OSC_IN)   ─┬─ 8 MHz Crystal ─┬─ PH1 (OSC_OUT)
                │                  │
               20pF               20pF
                │                  │
               GND                GND
```

**Low-Speed External (LSE)**: 32.768 kHz
```
PC14 (OSC32_IN)  ─┬─ 32.768 kHz ─┬─ PC15 (OSC32_OUT)
                  │   Crystal    │
                 12pF            12pF
                  │               │
                 GND             GND
```

### 6.3 Reset and Boot

```
NRST (Pin 7) ──┬─ 100nF ── GND
               └─ 10kΩ ─── VDD

BOOT0 (Pin 44) ─ 10kΩ ─ GND  (Normal boot from Flash)
```

### 6.4 Debug Interface (SWD)

```
SWDIO (PA13, Pin 34) ─ 10kΩ pullup to VDD
SWCLK (PA14, Pin 37) ─ 10kΩ pulldown to GND
```

### 6.5 LED Connections

```
LED_SYSTEM (PB12) ──┬─ 470Ω ─ LED ─ GND
LED_UPLINK (PB13) ──┤
LED_DOWNLINK(PB14) ─┤
LED_FAULT  (PB2)  ──┘

Note: Use current-limiting resistors appropriate for LED type
```

---

## 7. Pin Usage Summary

| Function | Pin Count |
|----------|-----------|
| **Assigned** | 30 |
| **Reserved** | 8 (USB, Debug, Oscillators) |
| **Available** | ~12 |
| **Not Available** | 14 (Package limitation) |

---

**End of Document**
