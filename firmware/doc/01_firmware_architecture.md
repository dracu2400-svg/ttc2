# TTC 2.0 Firmware Architecture Documentation

## Document Information

- **Version**: 2.0 (STM32L476RG Port)
- **Date**: 2025
- **Author**: TTC 2.0 Development Team
- **Target**: STM32L476RG Microcontroller

---

## Table of Contents

1. [Overview](#overview)
2. [System Architecture](#system-architecture)
3. [Layer Architecture](#layer-architecture)
4. [Memory Organization](#memory-organization)
5. [Build System](#build-system)
6. [Directory Structure](#directory-structure)

---

## 1. Overview

### 1.1 Purpose

The TTC 2.0 (Telemetry, Tracking and Command) firmware provides satellite communication capabilities for CubeSat missions. This document describes the firmware architecture after porting from MSP430F6659 to STM32L476RG.

### 1.2 Key Features

- **Multi-task Real-Time Operating System**: FreeRTOS kernel
- **Dual Radio Support**: Si446x (primary) and SX127x (backup) radio transceivers
- **Layered Architecture**: Clear separation between hardware and application
- **Modular Design**: Independent, reusable components
- **Hardware Abstraction**: Platform-independent upper layers

### 1.3 Target Hardware

| Component | Specification |
|-----------|--------------|
| **Microcontroller** | STM32L476RG |
| **Architecture** | ARM Cortex-M4F @ 80 MHz |
| **Flash Memory** | 1 MB |
| **SRAM** | 128 KB (96 KB + 32 KB) |
| **Package** | LQFP64 |
| **Power Supply** | 3.3V from EPS |

---

## 2. System Architecture

### 2.1 High-Level Block Diagram

```
┌─────────────────────────────────────────────────────────────┐
│                    Application Layer                        │
│  ┌──────────┐  ┌──────────┐  ┌──────────┐  ┌──────────┐   │
│  │  Tasks   │  │  Data    │  │ Protocol │  │  System  │   │
│  │          │  │Structure │  │  Stack   │  │  Config  │   │
│  └──────────┘  └──────────┘  └──────────┘  └──────────┘   │
└─────────────────────────────────────────────────────────────┘
                             ↓
┌─────────────────────────────────────────────────────────────┐
│                    Device Layer                             │
│  ┌──────────┐  ┌──────────┐  ┌──────────┐  ┌──────────┐   │
│  │  Radio   │  │  Antenna │  │   EPS    │  │  Storage │   │
│  │  Module  │  │ Interface│  │Interface │  │  Media   │   │
│  └──────────┘  └──────────┘  └──────────┘  └──────────┘   │
│  ┌──────────┐  ┌──────────┐  ┌──────────┐                 │
│  │   LEDs   │  │ Watchdog │  │  Sensors │                 │
│  └──────────┘  └──────────┘  └──────────┘                 │
└─────────────────────────────────────────────────────────────┘
                             ↓
┌─────────────────────────────────────────────────────────────┐
│                    Driver Layer                             │
│  ┌──────────┐  ┌──────────┐  ┌──────────┐  ┌──────────┐   │
│  │   UART   │  │   SPI    │  │   I2C    │  │   ADC    │   │
│  └──────────┘  └──────────┘  └──────────┘  └──────────┘   │
│  ┌──────────┐  ┌──────────┐  ┌──────────┐  ┌──────────┐   │
│  │   GPIO   │  │  Timer   │  │  Flash   │  │ Watchdog │   │
│  └──────────┘  └──────────┘  └──────────┘  └──────────┘   │
└─────────────────────────────────────────────────────────────┘
                             ↓
┌─────────────────────────────────────────────────────────────┐
│                     HAL Layer                               │
│              STM32L4 HAL/LL Drivers                         │
│         (GPIO, UART, SPI, I2C, Timer, etc.)                 │
└─────────────────────────────────────────────────────────────┘
                             ↓
┌─────────────────────────────────────────────────────────────┐
│                    Hardware                                 │
│                  STM32L476RG                                │
└─────────────────────────────────────────────────────────────┘
```

### 2.2 Operating System

**FreeRTOS Kernel v10.2.1+**

- **Port**: ARM Cortex-M4F (GCC)
- **Scheduling**: Preemptive priority-based
- **Tick Rate**: 1000 Hz (1 ms)
- **Max Priorities**: 6 (0 = idle, 5 = highest)
- **Heap**: 40 KB (heap_4.c with coalescence)

---

## 3. Layer Architecture

### 3.1 Layer Responsibilities

#### Application Layer (`firmware/app/`)

**Purpose**: Implements business logic and satellite-specific functionality

**Components**:
- **Tasks** (`tasks/`): FreeRTOS tasks for concurrent operations
- **Libraries** (`libs/`): Application-level utilities and protocols
- **Data Structures** (`structs/`): Packet formats and data types
- **Configuration** (`config/`): Application-specific settings

**Examples**:
- Uplink command processing
- Downlink packet generation
- Telemetry collection
- Time synchronization

#### Device Layer (`firmware/devices/`)

**Purpose**: Provides high-level abstractions for hardware modules

**Components**:
- **Radio** (`radio/`): Si446x/SX127x radio transceiver control
- **Antenna** (`isis_antenna/`): ISIS antenna deployment system
- **Watchdog** (`watchdog/`): Internal and external watchdog management
- **LEDs** (`leds/`): Status indicator control
- **Sensors** (`temp_sensor/`, `power_monitor/`): Sensor interfaces
- **Media** (`media/`): Flash storage management

**Characteristics**:
- Device-specific logic
- State machines
- Error handling
- Hardware independence (uses driver layer)

#### Driver Layer (`firmware/drivers/`)

**Purpose**: Provides peripheral abstractions with consistent APIs

**Drivers**:
- **UART** (`uart/`): Serial communication (3 ports)
- **SPI** (`spi/`): SPI bus communication (3 ports)
- **I2C** (`i2c/`): I2C bus communication (3 ports)
- **GPIO** (`gpio/`): General purpose I/O (70 pins)
- **ADC** (`adc/`): Analog-to-digital conversion
- **Timer** (`timer/`): Hardware timers
- **Flash** (`flash/`): Internal flash memory
- **Watchdog** (`wdt/`): Watchdog timer

**API Characteristics**:
- Simple, consistent interfaces
- Hardware-independent (abstract pin/port numbering)
- Error code return values
- Configurable via structures

#### HAL Layer (`firmware/hal/stm32l4xx/`)

**Purpose**: Provides low-level hardware access

**Components**:
- STM32L4 HAL drivers (from STMicroelectronics)
- Clock configuration
- Peripheral initialization
- Interrupt management

**Note**: This layer is MCU-specific and is the primary target for porting.

---

## 4. Memory Organization

### 4.1 STM32L476RG Memory Map

```
┌─────────────────────────┬─────────────────┬──────────────┐
│     Memory Region       │  Address Range  │     Size     │
├─────────────────────────┼─────────────────┼──────────────┤
│ Flash (Code/Data)       │ 0x08000000      │ 1024 KB      │
│                         │ 0x080FFFFF      │              │
├─────────────────────────┼─────────────────┼──────────────┤
│ SRAM1 (Main RAM)        │ 0x20000000      │ 96 KB        │
│                         │ 0x20017FFF      │              │
├─────────────────────────┼─────────────────┼──────────────┤
│ SRAM2 (Auxiliary)       │ 0x10000000      │ 32 KB        │
│                         │ 0x10007FFF      │              │
├─────────────────────────┼─────────────────┼──────────────┤
│ Peripherals             │ 0x40000000      │ 512 MB       │
│                         │ 0x5FFFFFFF      │              │
├─────────────────────────┼─────────────────┼──────────────┤
│ Cortex-M4 Internal      │ 0xE0000000      │ 512 MB       │
│                         │ 0xE00FFFFF      │              │
└─────────────────────────┴─────────────────┴──────────────┘
```

### 4.2 Flash Layout

```
0x08000000  ┌──────────────────────┐
            │ Vector Table         │  1 KB
            ├──────────────────────┤
            │ .text (Code)         │  ~200 KB
            │                      │
            ├──────────────────────┤
            │ .rodata (Constants)  │  ~50 KB
            │                      │
            ├──────────────────────┤
            │ .data (Init values)  │  ~10 KB
            ├──────────────────────┤
            │                      │
            │ Free Space           │  ~763 KB
            │                      │
0x080FFFFF  └──────────────────────┘
```

### 4.3 SRAM Layout

```
0x20000000  ┌──────────────────────┐  ← _sdata
            │ .data (Initialized)  │  ~10 KB
            ├──────────────────────┤  ← _sbss
            │ .bss (Zero-init)     │  ~5 KB
            ├──────────────────────┤  ← _ebss / __HeapBase
            │                      │
            │ FreeRTOS Heap        │  40 KB
            │ (heap_4)             │
            │                      │
            ├──────────────────────┤  ← __HeapLimit
            │                      │
            │ Task Stacks          │  ~35 KB
            │ (allocated by tasks) │
            │                      │
            ├──────────────────────┤
            │ Main Stack           │  4 KB
            │ (interrupts)         │
0x20018000  └──────────────────────┘  ← _estack
```

### 4.4 Memory Usage Breakdown

| Component | Size | Location | Purpose |
|-----------|------|----------|---------|
| Code (.text) | ~200 KB | Flash | Program instructions |
| Constants (.rodata) | ~50 KB | Flash | String literals, lookup tables |
| Initialized Data (.data) | ~10 KB | SRAM1 | Global/static variables |
| Zero-init Data (.bss) | ~5 KB | SRAM1 | Uninitialized globals |
| FreeRTOS Heap | 40 KB | SRAM1 | Dynamic allocation |
| Task Stacks | ~35 KB | SRAM1 | Per-task call stacks |
| Main Stack | 4 KB | SRAM1 | Interrupt handlers |
| **Total SRAM Used** | **~94 KB** | **SRAM1** | **Leaves 2 KB free** |

---

## 5. Build System

### 5.1 Compilation Overview

The firmware uses **GCC ARM Embedded** toolchain with custom Makefiles.

**Key Tools**:
- `arm-none-eabi-gcc`: Compiler
- `arm-none-eabi-ld`: Linker
- `arm-none-eabi-objcopy`: Binary generation
- `arm-none-eabi-size`: Size analysis

### 5.2 Compiler Flags

```makefile
# Target CPU
CFLAGS += -mcpu=cortex-m4
CFLAGS += -mthumb
CFLAGS += -mfpu=fpv4-sp-d16
CFLAGS += -mfloat-abi=hard

# Optimization
CFLAGS += -O2 -g3

# Defines
CFLAGS += -DSTM32L476xx
CFLAGS += -DUSE_HAL_DRIVER

# Warnings
CFLAGS += -Wall -Wextra

# Linker script
LDFLAGS += -T firmware/stm32l476rg_flash.ld
```

### 5.3 Build Targets

```bash
# Build firmware
make

# Clean build artifacts
make clean

# Flash to target
make flash

# View memory usage
make size
```

---

## 6. Directory Structure

```
firmware/
├── app/                    # Application layer
│   ├── tasks/              # FreeRTOS tasks
│   ├── libs/               # Application libraries
│   └── structs/            # Data structures
├── config/                 # Configuration headers
│   ├── FreeRTOSConfig_STM32L4.h
│   └── config.h
├── devices/                # Device abstractions
│   ├── radio/              # Si446x/SX127x radio
│   ├── isis_antenna/       # Antenna interface
│   ├── leds/               # LED control
│   ├── watchdog/           # Watchdog management
│   ├── temp_sensor/        # Temperature sensor
│   ├── power_monitor/      # INA22x power monitor
│   ├── obdh/               # OBDH interface
│   ├── eps/                # EPS interface
│   └── media/              # Flash storage
├── drivers/                # Peripheral drivers
│   ├── uart/               # UART driver
│   ├── spi/                # SPI driver
│   ├── i2c/                # I2C driver
│   ├── gpio/               # GPIO driver
│   ├── adc/                # ADC driver
│   ├── wdt/                # Watchdog driver
│   ├── flash/              # Flash driver
│   └── timer/              # Timer driver
├── freertos/               # FreeRTOS kernel
│   ├── portable/           # Port-specific code
│   │   └── GCC_ARM_CM4F/   # ARM Cortex-M4F port
│   └── MemMang/            # Memory management
├── hal/                    # Hardware abstraction layer
│   └── stm32l4xx/          # STM32L4 HAL drivers
│       ├── stm32l4xx_hal_conf.h
│       ├── stm32l476_system.h
│       └── stm32l476_system.c
├── libs/                   # Shared libraries
│   ├── ngham/              # NGHam protocol
│   └── driverlib/          # Legacy compatibility
├── system/                 # System-level code
│   ├── startup_stm32l476rg.c
│   └── sys_log/            # Debug logging
├── doc/                    # Documentation
│   ├── 01_firmware_architecture.md
│   ├── 02_datapath.md
│   ├── 03_interfaces.md
│   ├── 04_tasks.md
│   └── 05_pin_mapping.md
├── main.c                  # Application entry point
├── version.h               # Firmware version
├── stm32l476rg_flash.ld    # Linker script
└── Makefile                # Build system
```

---

## 7. Design Principles

### 7.1 Separation of Concerns

Each layer has a single, well-defined responsibility:
- **Application**: Business logic
- **Device**: Hardware module control
- **Driver**: Peripheral abstraction
- **HAL**: Low-level hardware access

### 7.2 Hardware Independence

Upper layers (Application, Device) are **hardware-independent**:
- Use abstract interfaces (GPIO_PIN_x, not PA5)
- Call driver functions, not HAL directly
- Portable to different MCUs with driver layer changes

### 7.3 Modularity

Components are **loosely coupled**:
- Minimal dependencies between modules
- Clear interfaces (header files)
- Reusable across projects

### 7.4 Error Handling

Consistent error handling strategy:
- Return codes: 0 = success, negative = error
- Logging via `sys_log` module
- Assertions in debug builds

---

## 8. Migration from MSP430

### 8.1 Changes from MSP430F6659 to STM32L476RG

| Aspect | MSP430F6659 | STM32L476RG | Impact |
|--------|-------------|-------------|--------|
| Architecture | 16-bit RISC | 32-bit ARM Cortex-M4F | Faster, more powerful |
| Clock Speed | 32 MHz | 80 MHz | 2.5× faster |
| Flash | 512 KB | 1024 KB | 2× more code space |
| RAM | 64 KB | 128 KB | 2× more RAM |
| FPU | No | Yes | Hardware floating point |
| Peripherals | USCI modules | USART/SPI/I2C | Similar functionality |

### 8.2 Porting Strategy

1. **Low-level** (HAL): Replace MSP430 DriverLib with STM32 HAL
2. **Mid-level** (Drivers): Update implementations to use STM32 HAL
3. **High-level** (Devices, App): Minimal or no changes

---

## 9. References

- STM32L476RG Datasheet: [DS10198](https://www.st.com/resource/en/datasheet/stm32l476rg.pdf)
- STM32L476RG Reference Manual: [RM0351](https://www.st.com/resource/en/reference_manual/rm0351-stm32l47xxx-stm32l48xxx-stm32l49xxx-and-stm32l4axxx-advanced-armbased-32bit-mcus-stmicroelectronics.pdf)
- FreeRTOS Documentation: [FreeRTOS.org](https://www.freertos.org/)
- ARM Cortex-M4 Generic User Guide: [ARM Documentation](https://developer.arm.com/documentation/100166/0001/)

---

**End of Document**
