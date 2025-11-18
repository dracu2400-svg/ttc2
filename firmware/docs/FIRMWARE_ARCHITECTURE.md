# TTC2 Firmware Architecture Documentation

## Overview

The TTC2 (Telemetry, Tracking, and Command) firmware is a sophisticated real-time satellite communication system built on the MSP430F/G microcontroller series with FreeRTOS. It provides robust RF communication, telemetry collection, and command processing capabilities for CubeSat missions.

### Key Specifications
- **Microcontroller**: MSP430F5659 or MSP430F6659
- **RTOS**: FreeRTOS v10.2.1
- **Clock Speeds**: 32 MHz (MCLK/SMCLK), 32.768 kHz (ACLK)
- **Heap Size**: 40 KB
- **Tick Rate**: 1000 Hz
- **RF Frequency**: 470 MHz
- **Version**: 1.0.0 (Production)

## Architecture Layers

The firmware follows a strict layered architecture with clear separation of concerns:

```
┌─────────────────────────────────────────────────────────────┐
│                    APPLICATION LAYER                         │
│  ┌─────────────────────────────────────────────────────┐   │
│  │  FreeRTOS Tasks (13 concurrent tasks)              │   │
│  │  - Communication Management (Downlink/Uplink)      │   │
│  │  - Server Interfaces (OBDH/EPS)                    │   │
│  │  - System Control (Watchdog, Reset, Time)          │   │
│  │  - Telemetry (Sensors, Antenna)                    │   │
│  │  - Deployment (Antenna)                            │   │
│  └─────────────────────────────────────────────────────┘   │
│                                                              │
│  ┌─────────────────────────────────────────────────────┐   │
│  │  Communication Libraries                            │   │
│  │  - NGHAM (FEC encoding/decoding)                    │   │
│  │  - FSP (Frame protocol)                             │   │
│  │  - CMDPR (Command/Parameter protocol)              │   │
│  └─────────────────────────────────────────────────────┘   │
└─────────────────────────────────────────────────────────────┘
                            ↓
┌─────────────────────────────────────────────────────────────┐
│                     DEVICE LAYER                             │
│  ┌──────────────┐  ┌──────────────┐  ┌──────────────┐      │
│  │    Radio     │  │   Antenna    │  │  Power Sensor│      │
│  │  Si446x/     │  │   ISIS       │  │  INA220/226  │      │
│  │  SX127x      │  │              │  │              │      │
│  └──────────────┘  └──────────────┘  └──────────────┘      │
│  ┌──────────────┐  ┌──────────────┐  ┌──────────────┐      │
│  │    OBDH      │  │     EPS      │  │  Temp Sensor │      │
│  │  Interface   │  │  Interface   │  │     ADC      │      │
│  └──────────────┘  └──────────────┘  └──────────────┘      │
│  ┌──────────────┐  ┌──────────────┐  ┌──────────────┐      │
│  │   Watchdog   │  │     LEDs     │  │    Media     │      │
│  │   TPS382x    │  │   Status     │  │   Storage    │      │
│  └──────────────┘  └──────────────┘  └──────────────┘      │
└─────────────────────────────────────────────────────────────┘
                            ↓
┌─────────────────────────────────────────────────────────────┐
│                     DRIVER LAYER                             │
│  ┌──────────────┐  ┌──────────────┐  ┌──────────────┐      │
│  │  SPI Master  │  │  I2C Master  │  │     UART     │      │
│  │  6 Ports     │  │  3 Ports     │  │   3 Ports    │      │
│  │  (0-5)       │  │  (0-2)       │  │   (0-2)      │      │
│  └──────────────┘  └──────────────┘  └──────────────┘      │
│  ┌──────────────┐  ┌──────────────┐  ┌──────────────┐      │
│  │  SPI Slave   │  │     GPIO     │  │     ADC      │      │
│  │  OBDH Comms  │  │   70 Pins    │  │   12-bit     │      │
│  └──────────────┘  └──────────────┘  └──────────────┘      │
│  ┌──────────────┐  ┌──────────────┐  ┌──────────────┐      │
│  │    Flash     │  │   Watchdog   │  │     ISR      │      │
│  │   Internal   │  │   WDT_A      │  │   Handler    │      │
│  └──────────────┘  └──────────────┘  └──────────────┘      │
└─────────────────────────────────────────────────────────────┘
                            ↓
┌─────────────────────────────────────────────────────────────┐
│              HAL LAYER (TI DriverLib v2.91.11.01)           │
│  ┌──────────────────────────────────────────────────────┐  │
│  │  eUSCI Modules (SPI/I2C/UART)                        │  │
│  │  GPIO Port Mapping                                   │  │
│  │  ADC10/ADC12 Controllers                             │  │
│  │  Timer A/B/D                                         │  │
│  │  Clock System (UCS)                                  │  │
│  │  Flash Controller                                    │  │
│  │  Watchdog (WDT_A)                                    │  │
│  └──────────────────────────────────────────────────────┘  │
└─────────────────────────────────────────────────────────────┘
                            ↓
┌─────────────────────────────────────────────────────────────┐
│                   HARDWARE LAYER                             │
│  ┌──────────────────────────────────────────────────────┐  │
│  │  MSP430F5659/F6659 Microcontroller                   │  │
│  │  Si446x/SX127x RF Transceiver                        │  │
│  │  ISIS Antenna Deployment System                      │  │
│  │  INA220/226 Power Sensors                            │  │
│  │  TPS382x Watchdog/Supervisor                         │  │
│  │  TCA4311A I2C Level Shifter                          │  │
│  └──────────────────────────────────────────────────────┘  │
└─────────────────────────────────────────────────────────────┘
```

## Directory Structure

```
firmware/
├── main.c                  # Entry point and system initialization
├── version.h               # Version control (v1.0.0)
├── lnk_msp430f5659.cmd    # Linker script for F5659
├── lnk_msp430f6659.cmd    # Linker script for F6659
│
├── app/                    # Application Layer
│   ├── tasks/             # FreeRTOS task implementations
│   │   ├── startup.c/h           # System initialization task
│   │   ├── watchdog_reset.c/h    # Watchdog management
│   │   ├── heartbeat.c/h         # System heartbeat
│   │   ├── system_reset.c/h      # Reset handler
│   │   ├── radio_reset.c/h       # Radio recovery
│   │   ├── read_sensors.c/h      # Sensor data collection
│   │   ├── time_control.c/h      # System time management
│   │   ├── eps_server.c/h        # EPS module interface
│   │   ├── obdh_server.c/h       # OBDH SPI communication
│   │   ├── downlink_manager.c/h  # TX packet management
│   │   ├── uplink_manager.c/h    # RX packet management
│   │   ├── antenna_deployment.c/h # Antenna deployment logic
│   │   └── read_antenna.c/h      # Antenna telemetry
│   │
│   ├── libs/              # Communication libraries
│   │   ├── ngham-1.0/    # NGHAM FEC encoding (Reed-Solomon)
│   │   ├── fsp/          # Frame protocol
│   │   └── fsat_pkt/     # Satellite packet format
│   │
│   └── structs/           # Data structures
│       ├── ttc_data.h    # Central telemetry buffer
│       └── transmission_buf.h  # Packet queues
│
├── config/                 # Configuration files
│   ├── config.h           # Main system configuration
│   ├── radio_0_config.h   # Si446x radio config option 0
│   └── radio_1_config.h   # Si446x radio config option 1
│
├── devices/                # Device Abstraction Layer
│   ├── radio/             # Radio device abstraction
│   ├── antenna/           # Antenna controller
│   ├── obdh/              # OBDH interface
│   ├── eps/               # EPS interface
│   ├── power_sensor/      # INA220/226 interface
│   ├── temp_sensor/       # Temperature sensors
│   ├── leds/              # Status LEDs
│   ├── media/             # Data storage
│   └── watchdog/          # Watchdog timer interface
│
├── drivers/                # Hardware Driver Layer
│   ├── spi/               # SPI master driver (6 ports)
│   ├── spi_slave/         # SPI slave driver (OBDH)
│   ├── i2c/               # I2C master driver (3 ports)
│   ├── uart/              # UART driver (3 ports)
│   ├── gpio/              # GPIO driver (70 pins)
│   ├── adc/               # 12-bit ADC driver
│   ├── wdt/               # Watchdog driver
│   ├── flash/             # Internal flash driver
│   ├── si446x/            # Si446x radio IC driver
│   ├── sx127x/            # SX127x radio IC driver
│   ├── isis_antenna/      # ISIS antenna controller driver
│   ├── ina22x/            # INA220/226 power sensor driver
│   ├── tca4311a/          # I2C level shifter driver
│   ├── tps382x/           # Watchdog/supervisor driver
│   └── isr/               # Interrupt service routines
│
├── hal/                    # Hardware Abstraction Layer
│   └── driverlib/         # TI MSP430 DriverLib v2.91.11.01
│
├── freertos/               # FreeRTOS v10.2.1 kernel
│   ├── source/            # Core RTOS source
│   ├── portable/          # MSP430 port
│   └── include/           # RTOS headers
│
├── system/                 # System utilities
│   ├── cmdpr.h            # Command/Parameter protocol definitions
│   ├── sys_log/           # Debug logging system
│   └── version/           # Version management
│
├── tests/                  # Unit and integration tests
│   └── ...
│
└── docs/                   # Documentation (this folder)
    ├── FIRMWARE_ARCHITECTURE.md
    ├── PIN_MAPPING.md
    ├── DATA_PATHS.md
    └── INTERFACES.md
```

## Core Components

### 1. Application Layer Tasks

The firmware runs 13 concurrent FreeRTOS tasks with different priorities and execution periods:

| Task | Priority | Period (ms) | Stack (bytes) | Purpose |
|------|----------|-------------|---------------|---------|
| Startup | 4 | One-shot | 3000 | System initialization and device setup |
| Downlink Manager | 3 | 150 | 2000 | Manages TX packet queue and transmission |
| Uplink Manager | 3 | 300 | 2000 | Manages RX packet queue and reception |
| OBDH Server | 3 | 500 | 2000 | Handles OBDH master communication via SPI |
| EPS Server | 3 | 500 | 2000 | Interfaces with EPS module (Module 1 only) |
| Watchdog Reset | 2 | 1000 | 1000 | Periodically resets watchdog timer |
| Heartbeat | 2 | 500 | 1500 | System health monitoring |
| System Reset | 2 | 10000 | 1500 | Monitors for reset conditions |
| Radio Reset | 2 | 5000 | 1500 | Radio fault recovery |
| Read Sensors | 2 | 1000 | 2000 | Collects telemetry from all sensors |
| Time Control | 2 | 500 | 2500 | System time management |
| Antenna Deployment | 1 | 5000 | 1500 | Manages antenna deployment sequence |
| Read Antenna | 1 | 10000 | 1500 | Reads antenna telemetry and status |

**Task Synchronization:**
- All tasks wait for the Startup task to complete initialization
- Event groups (`task_startup_status`) coordinate task startup
- Mutex protection for shared resources (e.g., radio access)

### 2. Device Layer

#### Radio Device (Si446x/SX127x)
- **Purpose**: RF transceiver for 470 MHz communication
- **Interface**: SPI PORT 3
- **Features**:
  - Long packet TX/RX support
  - Configurable via XML framework
  - Mutex-protected access (100 ms timeout)
  - Dual configuration support (radio_0_config.h or radio_1_config.h)

#### Antenna Device (ISIS)
- **Purpose**: Antenna deployment controller
- **Interface**: I2C PORT 2
- **Addresses**: 0x31 (UC_A), 0x32 (UC_B)
- **Features**:
  - 4 independent antenna elements
  - Temperature monitoring
  - Deployment status tracking
  - Configurable burn times (10-20 sec)

#### OBDH Interface
- **Purpose**: Communication with On-Board Data Handling computer
- **Interface**: SPI Slave (PORT 2)
- **Control Pins**:
  - EN: GPIO_PIN_69
  - RDY: GPIO_PIN_62
- **Protocol**: CMDPR (Command/Parameter)
- **Packet Size**: Up to 220 bytes

#### Power Sensor (INA220/INA226)
- **Purpose**: Current, voltage, and power monitoring
- **Interface**: I2C PORT 0
- **Features**:
  - Real-time power measurements
  - Configurable slave addresses
  - High precision monitoring

#### Temperature Sensor
- **Purpose**: System temperature monitoring
- **Interface**: ADC
- **Resolution**: 12-bit

#### Watchdog (TPS382x)
- **Purpose**: System supervision and reset
- **Interface**: GPIO
- **Features**:
  - Manual reset pin control
  - Voltage monitoring
  - Periodic reset requirement

### 3. Communication Protocols

#### NGHAM Protocol
- **Purpose**: RF packet encoding/decoding with error correction
- **Features**:
  - Reed-Solomon Forward Error Correction (FEC)
  - CCSDS scrambler for spectrum optimization
  - CRC-CCITT validation
  - Supports packets up to 255 bytes
- **Structure**:
  ```
  [Preamble/Sync (8 bytes)] [Payload (variable)] [CRC16]
  ```

#### CMDPR Protocol
- **Purpose**: Command and parameter exchange with OBDH
- **Commands**:
  - `0x01` - READ_PARAM: Read telemetry parameter
  - `0x02` - WRITE_PARAM: Write control parameter
  - `0x03` - TRANSMIT_PACKET: Queue packet for downlink
  - `0x04` - READ_FIRST_PACKET: Get received uplink packet

- **Parameters** (24 total):
  - Device ID and version info
  - System telemetry (voltage, current, temp, time)
  - Radio status (TX/RX counters, RSSI, last error)
  - Antenna status (deployment state, temperature)
  - Buffer status (FIFO read/write positions)

- **Packet Structure**:
  ```c
  typedef struct {
      uint8_t command;      // Command ID (1-4)
      uint8_t parameter;    // Parameter ID (0-23)
      cmdpr_data_t data;    // Variable-length data
  } cmdpr_package_t;
  ```

#### FSP Protocol
- **Purpose**: Frame-based communication
- **Features**:
  - CRC16 checksum protection
  - Frame delimiting

### 4. Data Structures

#### TTC Data Buffer
Central telemetry storage structure shared across all tasks:

```c
typedef struct {
    // System identification
    uint8_t device_id;
    uint16_t hardware_version;
    uint32_t firmware_version;

    // System telemetry
    uint32_t timestamp;           // System time
    uint16_t temperature;         // °C × 100
    uint16_t voltage;             // mV
    uint16_t current;             // mA
    uint16_t power;               // mW
    uint8_t last_reset_cause;     // Reset reason code

    // Radio telemetry
    radio_data_t radio;
    struct {
        uint32_t tx_packet_counter;
        uint32_t rx_packet_counter;
        int16_t last_rssi;        // dBm
        uint8_t last_error;
    };

    // Antenna telemetry
    antenna_telemetry_t antenna;
    struct {
        uint8_t status;           // Deployment status bits
        uint16_t temperature;     // °C × 100
        uint8_t deployed_flags;
    };

    // Communication buffers
    transmission_buf_t down_buf;  // TX queue: 5 × 230 bytes
    transmission_buf_t up_buf;    // RX queue: 5 × 230 bytes
} ttc_data_t;
```

#### Transmission Buffer
Circular queue for packet management:

```c
typedef struct {
    uint8_t packets[5][230];      // 5 packet slots
    uint8_t read_position;        // Read pointer
    uint8_t write_position;       // Write pointer
} transmission_buf_t;
```

## System Initialization Sequence

```
┌─────────────────────────────────────────────────────────────┐
│                         POWER ON                             │
└───────────────────────────┬─────────────────────────────────┘
                            ↓
                   ┌────────────────┐
                   │  main() Entry  │
                   └────────┬───────┘
                            ↓
                   ┌─────────────────┐
                   │ Watchdog Init   │
                   │ (TPS382x)       │
                   └────────┬────────┘
                            ↓
                   ┌─────────────────┐
                   │  Clock Setup    │
                   │  MCLK: 32 MHz   │
                   │  SMCLK: 32 MHz  │
                   │  ACLK: 32.768kHz│
                   └────────┬────────┘
                            ↓
                   ┌─────────────────┐
                   │ Create Tasks    │
                   │ (13 FreeRTOS    │
                   │  tasks)         │
                   └────────┬────────┘
                            ↓
                   ┌─────────────────┐
                   │ Start Scheduler │
                   │ (FreeRTOS)      │
                   └────────┬────────┘
                            ↓
              ┌─────────────────────────┐
              │    Startup Task         │
              │   (Priority 4)          │
              └────────┬────────────────┘
                       ↓
      ┌────────────────┴────────────────┐
      ↓                                  ↓
┌────────────┐                    ┌────────────┐
│ Initialize │                    │ Initialize │
│  Drivers   │                    │  Devices   │
└─────┬──────┘                    └─────┬──────┘
      │                                  │
      │  - GPIO (70 pins)               │  - Radio (Si446x)
      │  - SPI (6 ports)                │  - Antenna (ISIS)
      │  - I2C (3 ports)                │  - Power Sensor
      │  - UART (3 ports)               │  - OBDH Interface
      │  - ADC                          │  - Watchdog
      │  - Flash                        │  - LEDs
      │                                  │
      └────────────────┬─────────────────┘
                       ↓
              ┌─────────────────┐
              │  Start Radio    │
              │  in RX Mode     │
              └────────┬────────┘
                       ↓
              ┌─────────────────┐
              │ Set Event Flag  │
              │ TASK_STARTUP_   │
              │     DONE        │
              └────────┬────────┘
                       ↓
         ┌─────────────────────────┐
         │  All Other Tasks Start  │
         │   (12 tasks waiting)    │
         └─────────────────────────┘
```

## Key Architectural Patterns

1. **Layered Architecture**
   - Clear separation between application, device, driver, and HAL layers
   - Each layer has well-defined interfaces
   - Minimizes coupling between layers

2. **Device Abstraction**
   - Common interfaces (init, read, write) across similar devices
   - Hardware-independent device layer
   - Easy to swap or upgrade hardware components

3. **Mutex Protection**
   - Si446x radio uses mutex for concurrent access
   - 100 ms timeout to prevent deadlocks
   - Ensures thread-safe operation

4. **Event Synchronization**
   - FreeRTOS event groups coordinate task startup
   - Prevents tasks from running before initialization complete
   - Clean separation of initialization and runtime phases

5. **Circular Buffers**
   - Efficient packet queue management
   - Fixed memory allocation (no dynamic allocation)
   - Simple read/write pointer management

6. **Error Handling**
   - Consistent return codes (0 = success, -1 = error)
   - Reset cause tracking
   - Watchdog protection for fault recovery

7. **Configuration Management**
   - Compile-time configuration via config.h
   - Feature enable/disable flags
   - Easy customization for different mission profiles

## Memory Map

### Flash Memory
- **Code Section**: Program code and constants
- **Info Section**: Configuration and calibration data
- **Vector Table**: Interrupt vectors

### RAM
- **Data Section**: Initialized variables
- **BSS Section**: Uninitialized variables
- **Heap**: FreeRTOS dynamic allocation (40 KB)
- **Stack**: Task stacks (total ~27 KB across all tasks)

### Peripheral Registers
- **TI DriverLib** provides abstracted access to all peripheral registers
- Memory-mapped I/O for direct hardware access

## Power Management

The MSP430 provides multiple low-power modes (LPM0-4), though the current firmware primarily operates in active mode due to continuous RF monitoring and task scheduling requirements.

**Future Optimization Opportunities:**
- Use tickless idle mode for extended sleep periods
- Implement sleep scheduling between communication windows
- Utilize MSP430 LPM3 during idle periods

## Build System

- **Compiler**: TI MSP430 GCC or Code Composer Studio
- **Makefile**: Provided for command-line builds
- **Linker Scripts**: Separate scripts for F5659 and F6659 variants
- **CCS Project**: .ccsproject, .cproject files for IDE integration

## Version Control

Current firmware version: **v1.0.0 (Production)**

Defined in `/firmware/version.h`:
```c
#define FIRMWARE_VERSION        "1.0.0"
#define FIRMWARE_STATUS         "Production"
#define FIRMWARE_AUTHOR         "SpaceLab"
```

## References

- See [PIN_MAPPING.md](PIN_MAPPING.md) for detailed pin assignments
- See [DATA_PATHS.md](DATA_PATHS.md) for communication flow diagrams
- See [INTERFACES.md](INTERFACES.md) for interface specifications
- Main configuration: `/firmware/config/config.h`
- FreeRTOS config: `/firmware/freertos/include/FreeRTOSConfig.h`
