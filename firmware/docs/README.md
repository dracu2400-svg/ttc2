# TTC2 Firmware Documentation

Welcome to the comprehensive documentation for the TTC2 (Telemetry, Tracking, and Command) firmware. This documentation provides detailed information about the firmware architecture, hardware interfaces, data flows, and pin mappings.

## Table of Contents

1. [Firmware Architecture](#firmware-architecture)
2. [Pin Mapping and GPIO Configuration](#pin-mapping-and-gpio-configuration)
3. [Data Paths and Communication Flows](#data-paths-and-communication-flows)
4. [Interface Specifications](#interface-specifications)

---

## Documentation Overview

### 1. Firmware Architecture

**File**: [FIRMWARE_ARCHITECTURE.md](FIRMWARE_ARCHITECTURE.md)

This document provides a comprehensive overview of the TTC2 firmware architecture, including:

- **System Overview**: Key specifications and design philosophy
- **Architecture Layers**: Application, Device, Driver, HAL, and Hardware layers
- **Directory Structure**: Complete firmware organization
- **Core Components**: Detailed description of all firmware modules
  - Application Layer Tasks (13 FreeRTOS tasks)
  - Device Abstraction Layer
  - Hardware Driver Layer
  - Communication Protocols (NGHAM, CMDPR, FSP)
- **System Initialization**: Boot sequence and startup flow
- **Task Scheduling**: FreeRTOS task priorities and timing
- **Configuration System**: Compile-time and runtime configuration
- **Architectural Patterns**: Design patterns used throughout the firmware

**Topics Covered:**
- FreeRTOS real-time operating system integration
- Radio communication (Si446x/SX127x at 470 MHz)
- Antenna deployment system (ISIS)
- Power monitoring (INA220/INA226)
- OBDH interface (SPI slave with CMDPR protocol)
- System telemetry and health monitoring
- Watchdog and fault recovery

---

### 2. Pin Mapping and GPIO Configuration

**File**: [PIN_MAPPING.md](PIN_MAPPING.md)

This document provides detailed pin assignments for the MSP430F5659/F6659 microcontroller:

- **GPIO Abstraction**: Logical pin numbering (GPIO_PIN_0 to GPIO_PIN_69)
- **Physical Port Mapping**: GPIO to MSP430 port correlation
- **SPI Pin Assignments**: All 6 SPI ports with detailed pinouts
  - SPI PORT 0: General purpose
  - SPI PORT 1: General purpose
  - SPI PORT 2: OBDH communication
  - SPI PORT 3: Radio transceiver (Si446x/SX127x)
  - SPI PORT 4: General purpose
  - SPI PORT 5: General purpose
  - SPI Slave: OBDH interface
- **I2C Pin Assignments**: All 3 I2C ports
  - I2C PORT 0: Power sensors (INA220/INA226)
  - I2C PORT 1: General purpose
  - I2C PORT 2: ISIS antenna controller
- **UART Pin Assignments**: All 3 UART ports
  - UART PORT 0: Debug console (115200 bps)
  - UART PORT 1: General purpose
  - UART PORT 2: General purpose
- **Device-Specific Pins**: Radio, antenna, OBDH, watchdog, LEDs
- **Pin Configuration Tables**: Complete port-by-port pin assignments
- **Critical GPIO Pins**: Shared pins and initialization requirements

**Use Cases:**
- Hardware integration and verification
- Troubleshooting communication issues
- Adding new peripheral devices
- Understanding pin multiplexing

---

### 3. Data Paths and Communication Flows

**File**: [DATA_PATHS.md](DATA_PATHS.md)

This document describes how data flows through the TTC2 firmware system:

- **Central Data Structure**: TTC Data Buffer (`ttc_data_t`)
  - Device identification
  - System telemetry
  - Radio telemetry
  - Antenna telemetry
  - Communication buffers (circular queues)
- **Data Flow Paths**:
  - **Downlink Path**: Satellite → Ground Station
    - OBDH command processing
    - Packet queuing and management
    - NGHAM encoding
    - Radio transmission
  - **Uplink Path**: Ground Station → Satellite
    - Radio reception
    - NGHAM decoding
    - Packet storage
    - OBDH retrieval
  - **OBDH Command/Parameter Path**: CMDPR protocol flow
    - READ_PARAM command
    - WRITE_PARAM command
    - TRANSMIT_PACKET command
    - READ_FIRST_PACKET command
  - **Sensor Data Collection Path**: Telemetry gathering
    - Temperature sensors
    - Power sensors
    - Antenna status
    - Radio status
  - **System Initialization Flow**: Boot sequence
  - **Heartbeat and Monitoring Flow**: Health monitoring
  - **Antenna Deployment Flow**: Deployment sequence
- **Timing Diagrams**: Visual representation of data flow timing
- **Data Flow Summary**: Traffic patterns and buffer management
- **Mutex and Synchronization**: Thread safety mechanisms
- **Error Handling and Recovery**: Fault tolerance strategies
- **Performance Characteristics**: Latency, throughput, CPU utilization

**Use Cases:**
- Understanding system operation
- Debugging communication issues
- Optimizing performance
- Implementing new features
- Analyzing timing requirements

---

### 4. Interface Specifications

**File**: [INTERFACES.md](INTERFACES.md)

This document provides detailed technical specifications for all communication interfaces:

- **SPI Interfaces**:
  - SPI Master configuration (6 ports)
  - SPI Slave configuration (OBDH)
  - Si446x radio interface specifics
  - SPI timing requirements
  - Best practices
- **I2C Interfaces**:
  - I2C Master configuration (3 ports)
  - INA22x power sensor interface
  - ISIS antenna interface
  - I2C timing requirements (100 kHz, 400 kHz)
  - Best practices
- **UART Interfaces**:
  - UART configuration (3 ports)
  - Debug console setup (115200 bps)
  - System logging (sys_log)
  - Best practices
- **Protocol Specifications**:
  - **CMDPR Protocol**: Command/Parameter exchange
    - Packet structure
    - 4 commands (READ_PARAM, WRITE_PARAM, TRANSMIT_PACKET, READ_FIRST_PACKET)
    - 24 parameters
    - Usage examples
  - **NGHAM Protocol**: FEC encoding/decoding
    - Packet structure
    - Reed-Solomon error correction
    - CCSDS scrambler
    - CRC validation
- **Device-Specific Interfaces**:
  - Si446x radio commands and registers
  - TPS382x watchdog operation
- **Interface Timing and Performance**:
  - SPI timing parameters
  - I2C timing parameters (Standard and Fast mode)
  - UART timing parameters
- **Error Handling**: Error codes and recovery procedures

**Use Cases:**
- Implementing new device drivers
- Troubleshooting interface issues
- Optimizing communication performance
- Understanding protocol details
- Integrating with external systems

---

## Quick Reference

### Key System Parameters

| Parameter | Value |
|-----------|-------|
| Microcontroller | MSP430F5659 or MSP430F6659 |
| RTOS | FreeRTOS v10.2.1 |
| Main Clock (MCLK) | 32 MHz |
| Sub-system Clock (SMCLK) | 32 MHz |
| Auxiliary Clock (ACLK) | 32.768 kHz |
| Heap Size | 40 KB |
| Number of Tasks | 13 |
| RF Frequency | 470 MHz |
| RF Protocol | NGHAM with FEC |
| OBDH Protocol | CMDPR over SPI Slave |
| Firmware Version | 1.0.0 (Production) |

### Important File Locations

```
firmware/
├── main.c                          # System entry point
├── version.h                       # Version information
├── config/config.h                 # Main configuration
├── app/                            # Application layer
│   ├── tasks/                      # FreeRTOS tasks
│   ├── libs/                       # Communication protocols
│   └── structs/                    # Data structures
├── devices/                        # Device abstraction layer
├── drivers/                        # Hardware drivers
├── hal/                            # Hardware abstraction layer
├── system/cmdpr.h                  # CMDPR protocol definition
└── docs/                           # This documentation folder
    ├── README.md                   # This file
    ├── FIRMWARE_ARCHITECTURE.md    # Architecture overview
    ├── PIN_MAPPING.md              # Pin assignments
    ├── DATA_PATHS.md               # Data flow diagrams
    └── INTERFACES.md               # Interface specifications
```

### Common Tasks

#### Adding a New Device
1. Read [FIRMWARE_ARCHITECTURE.md](FIRMWARE_ARCHITECTURE.md) to understand the device layer
2. Check [PIN_MAPPING.md](PIN_MAPPING.md) for available pins
3. Review [INTERFACES.md](INTERFACES.md) for interface specifications
4. Create device driver in `firmware/devices/`
5. Update configuration in `firmware/config/config.h`

#### Debugging Communication Issues
1. Verify pin assignments in [PIN_MAPPING.md](PIN_MAPPING.md)
2. Check data flow in [DATA_PATHS.md](DATA_PATHS.md)
3. Review interface timing in [INTERFACES.md](INTERFACES.md)
4. Enable debug logging via UART PORT 0
5. Use sys_log to trace execution

#### Understanding Task Execution
1. Read task scheduling in [FIRMWARE_ARCHITECTURE.md](FIRMWARE_ARCHITECTURE.md)
2. Review timing diagrams in [DATA_PATHS.md](DATA_PATHS.md)
3. Check task priorities and periods
4. Analyze mutex usage and synchronization

#### Optimizing Performance
1. Study data flow paths in [DATA_PATHS.md](DATA_PATHS.md)
2. Review performance characteristics
3. Identify bottlenecks (task periods, buffer sizes)
4. Check CPU utilization and memory usage
5. Optimize critical paths

---

## Diagrams and Visual Aids

All documentation files include ASCII diagrams for:

- **Architecture Layers**: Visual representation of firmware structure
- **Data Flow Paths**: Step-by-step data movement through the system
- **Timing Diagrams**: Temporal relationships between tasks and events
- **Protocol Structures**: Packet formats and communication sequences
- **Pin Mappings**: Port and GPIO assignments
- **Initialization Sequence**: Boot flow and dependency order

---

## Additional Resources

### Related Documentation
- **TTC2 Main README**: `/firmware/README.md`
- **Changelog**: `/firmware/CHANGELOG`
- **License**: `/firmware/LICENSE` (GNU GPL v3)

### External References
- **MSP430F5659/F6659 Datasheet**: Texas Instruments
- **FreeRTOS Documentation**: https://www.freertos.org/
- **Si446x Radio Datasheet**: Silicon Labs
- **ISIS Antenna Documentation**: ISIS Space
- **INA220/INA226 Datasheet**: Texas Instruments
- **I2C Specification**: NXP Semiconductors
- **SPI Overview**: Motorola/NXP

### Source Code
- GitHub Repository: [SpaceLab TTC2](https://github.com/spacelab-ufsc/ttc2)
- Browse code online or clone locally
- All code is licensed under GNU GPL v3

---

## Document Conventions

### Notation
- **File Paths**: `/firmware/path/to/file.c`
- **Functions**: `function_name()`
- **Constants**: `CONSTANT_NAME`
- **GPIO Pins**: `GPIO_PIN_X`
- **Physical Pins**: `PX.Y`
- **Code Examples**: Enclosed in code blocks with syntax highlighting

### Units
- **Frequency**: Hz, kHz, MHz
- **Time**: µs, ms, s
- **Temperature**: °C (degrees Celsius)
- **Voltage**: mV (millivolts)
- **Current**: mA (milliamperes)
- **Power**: mW (milliwatts)
- **Data Size**: bytes, KB

### Abbreviations
- **ADC**: Analog-to-Digital Converter
- **CMDPR**: Command/Parameter Protocol
- **CRC**: Cyclic Redundancy Check
- **CS**: Chip Select
- **FEC**: Forward Error Correction
- **FIFO**: First In First Out
- **GPIO**: General Purpose Input/Output
- **HAL**: Hardware Abstraction Layer
- **I2C**: Inter-Integrated Circuit
- **ISIS**: Innovative Solutions In Space
- **MCLK**: Main Clock
- **MISO**: Master In Slave Out
- **MOSI**: Master Out Slave In
- **NGHAM**: Next Generation Ham (Amateur Radio Protocol)
- **OBDH**: On-Board Data Handling
- **RF**: Radio Frequency
- **RSSI**: Received Signal Strength Indicator
- **RTOS**: Real-Time Operating System
- **RX**: Receive
- **SMCLK**: Sub-system Main Clock
- **SPI**: Serial Peripheral Interface
- **TTC**: Telemetry, Tracking, and Command
- **TX**: Transmit
- **UART**: Universal Asynchronous Receiver/Transmitter
- **WDT**: Watchdog Timer

---

## Contributing to Documentation

If you find errors or areas for improvement in this documentation:

1. Report issues on the GitHub repository
2. Submit pull requests with corrections or enhancements
3. Follow the existing documentation style and conventions
4. Include diagrams and examples where appropriate
5. Update the table of contents if adding new sections

---

## Version History

| Version | Date | Author | Changes |
|---------|------|--------|---------|
| 1.0 | 2025 | Documentation Team | Initial comprehensive documentation release |

---

## License

This documentation is part of the TTC 2.0 project and is licensed under the GNU General Public License v3.0.

```
TTC 2.0 Documentation
Copyright The TTC 2.0 Contributors

This documentation is free to use, modify, and distribute under the terms
of the GNU General Public License as published by the Free Software
Foundation, either version 3 of the License, or (at your option) any
later version.

See LICENSE file for full details.
```

---

## Contact and Support

For questions, issues, or support:
- **GitHub Issues**: https://github.com/spacelab-ufsc/ttc2/issues
- **SpaceLab**: Federal University of Santa Catarina (UFSC), Brazil
- **Project**: TTC 2.0 - Telemetry, Tracking, and Command Module

---

**Happy coding and safe flights!** 🚀
