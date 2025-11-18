# STM32L476RG HAL Layer for TTC 2.0

This directory contains the Hardware Abstraction Layer (HAL) configuration for the STM32L476RG microcontroller port of TTC 2.0 firmware.

## Overview

The STM32L476RG is an ARM Cortex-M4 based microcontroller with the following specifications:
- **Core**: ARM Cortex-M4F with FPU @ 80 MHz
- **Flash**: 1 MB
- **SRAM**: 128 KB (96 KB + 32 KB)
- **Package**: LQFP64
- **Operating Voltage**: 1.71V - 3.6V

## HAL Structure

```
firmware/hal/stm32l4xx/
├── README.md                    # This file
├── stm32l4xx_hal_conf.h        # HAL configuration (enabled modules)
├── stm32l476_system.h          # System initialization header
├── stm32l476_system.c          # System initialization implementation
└── [STM32 HAL Driver files]    # To be added from STM32CubeMX
```

## Integration with STM32 HAL

### Option 1: STM32CubeMX Generated Code

1. **Generate HAL drivers** using STM32CubeMX for STM32L476RG
2. **Copy HAL source files** to this directory:
   - `stm32l4xx_hal_*.c` files
   - `stm32l4xx_hal_*.h` files
   - `stm32l4xx.h` device header
   - CMSIS core files

3. **Use provided configuration**:
   - Replace generated `stm32l4xx_hal_conf.h` with the one in this directory
   - Use `stm32l476_system.c` for clock configuration

### Option 2: Manual HAL Integration

1. **Download STM32CubeL4** package from STMicroelectronics
2. **Extract HAL drivers** from:
   ```
   STM32CubeL4/Drivers/STM32L4xx_HAL_Driver/
   ```

3. **Copy required files**:
   ```bash
   # HAL Source
   Src/stm32l4xx_hal.c
   Src/stm32l4xx_hal_rcc.c
   Src/stm32l4xx_hal_gpio.c
   Src/stm32l4xx_hal_uart.c
   Src/stm32l4xx_hal_spi.c
   Src/stm32l4xx_hal_i2c.c
   Src/stm32l4xx_hal_adc.c
   Src/stm32l4xx_hal_tim.c
   Src/stm32l4xx_hal_iwdg.c
   Src/stm32l4xx_hal_flash.c
   Src/stm32l4xx_hal_pwr.c
   Src/stm32l4xx_hal_cortex.c

   # HAL Headers
   Inc/stm32l4xx_hal_*.h

   # CMSIS Device
   STM32CubeL4/Drivers/CMSIS/Device/ST/STM32L4xx/Include/stm32l476xx.h
   STM32CubeL4/Drivers/CMSIS/Device/ST/STM32L4xx/Include/stm32l4xx.h
   STM32CubeL4/Drivers/CMSIS/Device/ST/STM32L4xx/Include/system_stm32l4xx.h

   # CMSIS Core
   STM32CubeL4/Drivers/CMSIS/Include/core_cm4.h
   STM32CubeL4/Drivers/CMSIS/Include/cmsis_gcc.h
   ```

## Clock Configuration

The TTC 2.0 firmware uses the following clock configuration on STM32L476RG:

| Clock Domain | Frequency | Source | Notes |
|-------------|-----------|--------|-------|
| SYSCLK | 80 MHz | PLL (HSE) | Maximum performance |
| HCLK | 80 MHz | SYSCLK / 1 | AHB bus clock |
| PCLK1 | 80 MHz | HCLK / 1 | APB1 peripherals |
| PCLK2 | 80 MHz | HCLK / 1 | APB2 peripherals |
| HSE | 8 MHz | External Crystal | Primary clock source |
| LSE | 32.768 kHz | External Crystal | RTC clock |

### PLL Configuration

```
HSE (8 MHz) → PLL → SYSCLK (80 MHz)

PLL Parameters:
- Source: HSE (8 MHz)
- M (Divider): 1     → VCO input = 8 MHz
- N (Multiplier): 20 → VCO output = 160 MHz
- R (Divider): 2     → SYSCLK = 80 MHz
- Q (Divider): 2     → USB/RNG = 80 MHz (if used)
- P (Divider): 7     → SAI = 22.86 MHz (if used)
```

## Peripheral Clock Assignments

| Peripheral | APB Bus | Max Frequency | TTC 2.0 Usage |
|-----------|---------|---------------|---------------|
| USART1 | APB2 | 80 MHz | Radio UART |
| USART2 | APB1 | 80 MHz | OBDH Communication |
| USART3 | APB1 | 80 MHz | EPS Communication |
| LPUART1 | APB1 | 80 MHz | Debug/Antenna |
| SPI1 | APB2 | 80 MHz | Radio SPI (Si446x) |
| SPI2 | APB1 | 80 MHz | External Sensors |
| SPI3 | APB1 | 80 MHz | Flash Memory |
| I2C1 | APB1 | 80 MHz | Power Monitor (INA22x) |
| I2C2 | APB1 | 80 MHz | Antenna Interface |
| I2C3 | APB1 | 80 MHz | External I2C |
| ADC1 | AHB | 80 MHz | Temperature Sensor |
| TIM2 | APB1 | 80 MHz | General Purpose |
| TIM6 | APB1 | 80 MHz | Radio Timing |
| IWDG | LSI | 32 kHz | Watchdog |

## Power Configuration

The STM32L476RG operates in **Voltage Scale Range 1** for 80 MHz operation:
- Core voltage: 1.2V (regulated)
- VDD: 3.3V (from TTC power supply)
- Flash latency: 4 wait states @ 80 MHz

## Compile Flags

Add these flags to your build system:

```makefile
# Device definition
CFLAGS += -DSTM32L476xx
CFLAGS += -DUSE_HAL_DRIVER

# ARM Cortex-M4F
CFLAGS += -mcpu=cortex-m4
CFLAGS += -mthumb
CFLAGS += -mfpu=fpv4-sp-d16
CFLAGS += -mfloat-abi=hard

# Optimization
CFLAGS += -O2
CFLAGS += -ffunction-sections
CFLAGS += -fdata-sections

# Include paths
CFLAGS += -I firmware/hal/stm32l4xx
CFLAGS += -I firmware/hal/stm32l4xx/CMSIS/Include
CFLAGS += -I firmware/hal/stm32l4xx/CMSIS/Device/ST/STM32L4xx/Include
```

## Linker Script

The STM32L476RG requires a specific linker script defining:
- Flash memory: 0x08000000 - 0x080FFFFF (1 MB)
- SRAM1: 0x20000000 - 0x20017FFF (96 KB)
- SRAM2: 0x10000000 - 0x10007FFF (32 KB)

See `firmware/stm32l476rg_flash.ld` for the complete linker script.

## Migration from MSP430

Key differences when migrating from MSP430F6659:

| Feature | MSP430F6659 | STM32L476RG |
|---------|-------------|-------------|
| Architecture | 16-bit RISC | 32-bit ARM Cortex-M4F |
| Max Frequency | 32 MHz | 80 MHz |
| Flash | 512 KB | 1 MB |
| RAM | 64 KB | 128 KB |
| FPU | No | Yes (single precision) |
| DMA Channels | 8 | 14 |
| Timers | Multiple (A, B, D) | TIM1-TIM17 |
| UART | USCI_A | USART/LPUART |
| SPI | USCI_A/B | SPI |
| I2C | USCI_B | I2C |
| ADC | 12-bit | 12-bit (faster) |

## References

- [STM32L476RG Datasheet](https://www.st.com/resource/en/datasheet/stm32l476rg.pdf)
- [STM32L476RG Reference Manual](https://www.st.com/resource/en/reference_manual/rm0351-stm32l47xxx-stm32l48xxx-stm32l49xxx-and-stm32l4axxx-advanced-armbased-32bit-mcus-stmicroelectronics.pdf)
- [STM32CubeL4 HAL Documentation](https://www.st.com/en/embedded-software/stm32cubel4.html)

## License

The STM32 HAL drivers are provided by STMicroelectronics under BSD 3-Clause license.
TTC 2.0 firmware is licensed under MIT License (see main LICENSE file).
