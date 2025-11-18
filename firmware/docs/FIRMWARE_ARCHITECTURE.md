# TTC 2.0 Firmware Architecture

## Overview

The TTC 2.0 (Telemetry, Tracking & Command) firmware is designed for CubeSat satellite communication systems. The architecture follows a layered design pattern that promotes modularity, portability, and maintainability.

## System Architecture

The firmware is organized into six distinct layers, each with specific responsibilities:

```
┌─────────────────────────────────────────────────────────┐
│              Application Layer (app/)                   │
│  ┌──────────────────┐  ┌──────────────────────────┐    │
│  │  FreeRTOS Tasks  │  │  Protocol Libraries      │    │
│  │  - Startup       │  │  - NGHam                 │    │
│  │  - Heartbeat     │  │  - FSP                   │    │
│  │  - Uplink/Downl. │  │  - FSAT Packets          │    │
│  │  - Radio Mgmt    │  │                          │    │
│  │  - Sensors       │  │                          │    │
│  │  - OBDH/EPS Srv  │  │                          │    │
│  └──────────────────┘  └──────────────────────────┘    │
├─────────────────────────────────────────────────────────┤
│           Device Abstraction Layer (devices/)           │
│  ┌──────────┐ ┌──────────┐ ┌──────────┐ ┌──────────┐  │
│  │  Radio   │ │ Antenna  │ │ Sensors  │ │   LEDs   │  │
│  │ Si446x   │ │ ISIS     │ │ INA22x   │ │          │  │
│  │ SX127x   │ │          │ │ TMP10x   │ │          │  │
│  └──────────┘ └──────────┘ └──────────┘ └──────────┘  │
│  ┌──────────────────┐ ┌──────────────────────────────┐│
│  │  OBDH Interface  │ │     EPS Interface            ││
│  └──────────────────┘ └──────────────────────────────┘│
├─────────────────────────────────────────────────────────┤
│            Driver Layer (drivers/)                      │
│  ┌──────┐ ┌──────┐ ┌──────┐ ┌──────┐ ┌──────┐        │
│  │ GPIO │ │ SPI  │ │ I2C  │ │ UART │ │ ADC  │        │
│  └──────┘ └──────┘ └──────┘ └──────┘ └──────┘        │
│  ┌──────┐ ┌──────────┐ ┌──────────┐                   │
│  │Flash │ │ Watchdog │ │   ISR    │                   │
│  └──────┘ └──────────┘ └──────────┘                   │
├─────────────────────────────────────────────────────────┤
│        Hardware Abstraction Layer (hal/)                │
│  ┌──────────────────────────────────────────────────┐  │
│  │  STM32 HAL/LL Drivers (STM32CubeL4)             │  │
│  │  - RCC (Clocks)    - GPIO                       │  │
│  │  - SPI             - I2C                        │  │
│  │  - USART           - ADC                        │  │
│  │  - Flash           - DMA                        │  │
│  │  - IWDG/WWDG       - Timers                     │  │
│  └──────────────────────────────────────────────────┘  │
├─────────────────────────────────────────────────────────┤
│            System Layer (system/)                       │
│  ┌──────────┐ ┌──────────┐ ┌──────────────┐           │
│  │  Clocks  │ │  System  │ │   Logging    │           │
│  │  Config  │ │   Init   │ │   Commands   │           │
│  └──────────┘ └──────────┘ └──────────────┘           │
├─────────────────────────────────────────────────────────┤
│            RTOS Layer (freertos/)                       │
│  ┌──────────────────────────────────────────────────┐  │
│  │  FreeRTOS v10.2.1                                │  │
│  │  - Task Scheduler   - Queues                     │  │
│  │  - Mutexes          - Semaphores                 │  │
│  │  - Timers           - Memory Management          │  │
│  │  - ARM Cortex-M4 Port                            │  │
│  └──────────────────────────────────────────────────┘  │
└─────────────────────────────────────────────────────────┘
          ↓                 ↓                  ↓
┌──────────────────────────────────────────────────────────┐
│           STM32L476RG Hardware                           │
│  ARM Cortex-M4F @ 80MHz, 128KB RAM, 1MB Flash          │
└──────────────────────────────────────────────────────────┘
```

## Layer Descriptions

### 1. Application Layer (`/firmware/app/`)

The application layer contains the high-level satellite functionality implemented as FreeRTOS tasks.

#### Tasks (`/firmware/app/tasks/`)

| Task | Priority | Period | Description |
|------|----------|--------|-------------|
| **startup** | Highest | Once | Initializes all subsystems at boot |
| **heartbeat** | Low | 1s | Toggles LED for visual feedback |
| **watchdog_reset** | High | 500ms | Periodically resets watchdog timer |
| **radio_reset** | Medium | Event | Manages radio module reset sequences |
| **read_sensors** | Medium | 10s | Acquires telemetry from sensors |
| **time_control** | Medium | 1s | Manages system time synchronization |
| **obdh_server** | High | Event | Handles OBDH interface communication |
| **eps_server** | High | Event | Handles EPS interface communication |
| **downlink_manager** | High | Event | Manages downlink packet transmission |
| **uplink_manager** | High | Event | Processes uplink commands |
| **antenna_deployment** | Critical | Event | Controls antenna deployment sequence |
| **system_reset** | Critical | Event | Performs controlled system reset |

#### Protocol Libraries (`/firmware/app/libs/`)

- **NGHam**: Forward Error Correction protocol
- **FSP**: Frame Synchronization Protocol
- **FSAT Packets**: FloripaSat packet format

### 2. Device Abstraction Layer (`/firmware/devices/`)

Provides high-level interfaces to hardware devices, abstracting the underlying driver complexity.

#### Radio Modules
- **Si446x**: Silicon Labs sub-GHz transceiver (UHF)
- **SX127x**: Semtech LoRa transceiver (VHF/UHF)

#### Antenna Systems
- **ISIS Antenna**: Deployable antenna controller

#### Sensors
- **INA22x**: Current/voltage/power monitor (I2C)
- **TMP10x**: Temperature sensors (I2C)
- **TCA4311a**: I2C bus buffer

#### Subsystem Interfaces
- **OBDH**: On-Board Data Handling interface
- **EPS**: Electrical Power System interface

#### Other Devices
- **LEDs**: Status indicators
- **Watchdog**: External watchdog timer (TPS382x)
- **Media**: Flash memory management

### 3. Driver Layer (`/firmware/drivers/`)

Low-level peripheral drivers that provide hardware-independent APIs.

#### Communication Drivers
- **GPIO**: General Purpose I/O control
- **SPI**: Serial Peripheral Interface (6 ports)
- **I2C**: Inter-Integrated Circuit
- **UART**: Serial communication

#### Other Drivers
- **ADC**: Analog-to-Digital Converter
- **Flash**: Internal flash memory operations
- **WDT**: Watchdog timer
- **ISR**: Interrupt service routines

### 4. Hardware Abstraction Layer (`/firmware/hal/`)

**Original (MSP430)**: TI DriverLib for MSP430F6659

**Ported (STM32)**: STM32 HAL/LL drivers from STM32CubeL4 package

This layer provides manufacturer-specific peripheral access. The driver layer interfaces with the HAL to maintain portability.

### 5. System Layer (`/firmware/system/`)

Core system services independent of application logic.

#### Components

**Clocks (`clocks.c`)**
- Configures system clock sources
- Sets up PLL for maximum performance
- Manages clock distribution to peripherals

**System (`system.c`)**
- System reset functionality
- Reset cause detection
- System time management
- Reset counter persistence
- Hardware version detection

**Logging (`sys_log.c`)**
- Logging infrastructure
- Debug message output

### 6. RTOS Layer (`/firmware/freertos/`)

FreeRTOS v10.2.1 provides the real-time operating system foundation.

#### Configuration (`/firmware/config/FreeRTOSConfig.h`)

**Original (MSP430)**:
- CPU Clock: 32 MHz
- Tick Rate: 1000 Hz
- Heap Size: 40 KB
- Tick Source: TIMER0_A0

**Ported (STM32)**:
- CPU Clock: 80 MHz
- Tick Rate: 1000 Hz (1ms tick)
- Heap Size: 64 KB (increased for STM32)
- Tick Source: SysTick Timer
- FPU Support: Enabled (Cortex-M4F)

## Data Flow

### Uplink (Command Reception)
```
Antenna → Radio → SPI Driver → Radio Device →
FSP Decoder → NGHam Decoder → Uplink Manager →
Command Processor → Subsystem Execution
```

### Downlink (Telemetry Transmission)
```
Sensor Reading → Device Layer → Data Structures →
FSAT Packet Encoder → NGHam Encoder → FSP Framing →
Radio Device → SPI Driver → Radio → Antenna
```

### Inter-Subsystem Communication
```
OBDH/EPS Subsystem ↔ UART Driver ↔ OBDH/EPS Server Task ↔
Application Tasks (via FreeRTOS queues)
```

## Memory Map

### STM32L476RG Memory Layout

```
0x0800 0000  ┌─────────────────────┐
             │                     │
             │   Flash (1024 KB)   │
             │   - Code            │
             │   - Constants       │
             │   - Bootloader      │
             │                     │
0x080F F000  ├─────────────────────┤
             │   Info Block (4KB)  │
             │   - Reset Counter   │
             │   - Persistent Data │
0x0810 0000  └─────────────────────┘

0x2000 0000  ┌─────────────────────┐
             │   SRAM1 (96 KB)     │
             │   - .data           │
             │   - .bss            │
             │   - Heap            │
             │   - Stack           │
             │   - FreeRTOS        │
0x2001 8000  ├─────────────────────┤
             │   SRAM2 (32 KB)     │
             │   - DMA buffers     │
             │   - Shared data     │
0x2002 0000  └─────────────────────┘

0x1000 0000  ┌─────────────────────┐
             │   SRAM2 Alias       │
             │   (32 KB)           │
0x1000 8000  └─────────────────────┘
```

## Configuration Files (`/firmware/config/`)

| File | Purpose |
|------|---------|
| `config.h` | Feature flags and compile-time configuration |
| `FreeRTOSConfig.h` | RTOS configuration parameters |
| `stm32l4xx_hal_conf.h` | STM32 HAL module selection |
| `stm32l4xx.h` | STM32 device definitions |
| `pin_map_stm32l476rg.h` | Pin mapping definitions |

## Build System

### Original (MSP430)
- **Toolchain**: TI Code Composer Studio (CCS)
- **Compiler**: TI ARM Compiler
- **Programmer**: UniFlash / MSP-FET

### Ported (STM32)
- **Toolchain**: GNU ARM Embedded Toolchain (arm-none-eabi-gcc)
- **Build System**: CMake or Makefile
- **IDE**: STM32CubeIDE (optional)
- **Programmer**: ST-Link, OpenOCD, or STM32CubeProgrammer

## Design Patterns

### 1. Hardware Abstraction
All hardware-specific code is isolated in the HAL and driver layers. Application code accesses hardware only through driver APIs.

### 2. Configuration Structures
Drivers use configuration structures for initialization:
```c
gpio_config_t config = {
    .mode = GPIO_MODE_OUTPUT
};
gpio_init(GPIO_PIN_0, config);
```

### 3. Return Status Codes
Functions return integer status codes:
- `0`: Success
- `negative`: Error code

### 4. Defensive Programming
- Input validation
- Error checking
- Null pointer checks
- Bounds checking

### 5. Modular Design
Each subsystem is self-contained with clearly defined interfaces.

## Porting Considerations

### MSP430F6659 → STM32L476RG

| Aspect | MSP430F6659 | STM32L476RG |
|--------|-------------|-------------|
| **Architecture** | 16-bit MSP430X | 32-bit ARM Cortex-M4F |
| **CPU Speed** | 32 MHz | 80 MHz |
| **RAM** | 64 KB | 128 KB |
| **Flash** | 512 KB | 1024 KB |
| **GPIO Pins** | 87 (100-pin) | 64 (LQFP64) |
| **SPI** | 4 USCI modules | 3 SPI peripherals |
| **I2C** | 4 USCI modules | 3 I2C peripherals |
| **UART** | 4 USCI modules | 3 USART/UART |
| **ADC** | 2x 12-bit | 3x 12-bit |
| **FPU** | No | Yes (single precision) |
| **DMA** | 8 channels | 14 channels |

### Key Changes Required

1. **Replace HAL Layer**: MSP430 DriverLib → STM32 HAL
2. **Update Clock Config**: UCS/FLL → RCC/PLL
3. **Remap Peripherals**: USCI → SPI/I2C/USART
4. **Update FreeRTOS Port**: MSP430X → ARM Cortex-M4F
5. **Remap GPIO Pins**: P1-P11 → PA-PH
6. **Update Reset Mechanism**: PMM → NVIC
7. **Update Build System**: CCS → GCC/CMake

## Resource Usage Estimates

### Flash Usage (approximate)
- FreeRTOS Kernel: ~20 KB
- HAL Drivers: ~50-100 KB
- Application Code: ~100-200 KB
- Protocol Libraries: ~30-50 KB
- **Total**: ~200-370 KB (< 40% of 1MB)

### RAM Usage (approximate)
- FreeRTOS Heap: 64 KB
- Task Stacks: ~16-32 KB
- Global Variables: ~10-20 KB
- Buffers: ~20-30 KB
- **Total**: ~110-146 KB (< 90% of 128 KB)

## Testing Strategy

### Unit Testing
- Individual driver functions
- Protocol encoding/decoding
- CRC calculations

### Integration Testing
- Task communication via queues
- Device initialization sequences
- End-to-end packet flow

### System Testing
- Complete uplink/downlink cycles
- Power cycling and reset recovery
- Long-duration stability testing

## References

- FreeRTOS Documentation: https://www.freertos.org/
- STM32L476RG Reference Manual: RM0351
- STM32L476RG Datasheet: DS10198
- TTC 2.0 Repository: https://github.com/spacelab-ufsc/ttc2

## Revision History

| Version | Date | Author | Description |
|---------|------|--------|-------------|
| 1.0 | 2024-11-18 | Port Team | Initial architecture documentation for STM32 port |
