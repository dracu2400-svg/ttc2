# TTC 2.0 Firmware Architecture Documentation

## Overview

This documentation provides comprehensive information about the **TTC 2.0 (Telemetry, Tracking, and Command)** firmware architecture. The TTC module is a critical subsystem in CubeSat satellites, responsible for communication between the satellite and ground station, as well as interfacing with the on-board computer (OBDH).

**Firmware Version**: 1.0+
**Target Platform**: MSP430 microcontroller
**RTOS**: FreeRTOS
**Primary Functions**:
- RF communication with ground station (VHF/UHF)
- SPI slave interface to satellite OBDH computer
- Telemetry collection and reporting
- Packet routing and buffering
- Antenna deployment control

---

## Documentation Structure

This documentation is organized into the following sections:

### 1. [Datapath Documentation](01-datapath.md)
**Focus**: Data structures, buffer management, and packet flow

**Topics Covered**:
- Core data structures (`ttc_data_t`, transmission buffers)
- Circular FIFO buffer implementation
- Datapath operations (add/pop packets)
- Uplink and downlink data flow diagrams
- Buffer management and thread safety
- Performance characteristics and latency analysis
- Configuration and customization options

**Read this if you want to understand**:
- How packets flow through the system
- Buffer management and queuing
- Data structure organization
- Performance tuning

---

### 2. [Interface Documentation](02-interfaces.md)
**Focus**: Communication interfaces and hardware abstraction

**Topics Covered**:
- SPI Master interface (radio, flash, peripherals)
- SPI Slave interface (OBDH communication with DMA)
- I2C interface (antenna, sensors)
- UART interface (debug logging)
- GPIO interface (digital I/O)
- ADC interface (analog measurements)
- Device driver usage examples
- Interface selection guide
- Performance comparison

**Read this if you want to understand**:
- How to communicate with external devices
- SPI/I2C/UART configuration and usage
- DMA-based transfers
- Interface troubleshooting

---

### 3. [Task Architecture Documentation](03-tasks-and-architecture.md)
**Focus**: FreeRTOS task structure and scheduling

**Topics Covered**:
- FreeRTOS configuration and parameters
- Complete task overview and responsibilities
- Task priorities and scheduling behavior
- Synchronization mechanisms (event groups, mutexes, critical sections)
- Firmware layer architecture
- System initialization sequence
- Memory management (stack, heap)
- Performance optimization tips

**Read this if you want to understand**:
- How tasks are organized and scheduled
- Task priorities and timing
- Synchronization between tasks
- Overall firmware architecture
- System startup sequence

---

### 4. [Protocol Documentation](04-protocols.md)
**Focus**: Communication protocols (CMDPR and NGHam)

**Topics Covered**:
- CMDPR protocol specification (OBDH↔TTC)
  - Packet format
  - Command types (READ_PARAM, WRITE_PARAM, TRANSMIT_PACKET, READ_FIRST_PACKET)
  - Parameter list
  - Dynamic DMA sizing
- NGHam protocol (RF error correction)
  - Encoding/decoding process
  - Error correction capability
  - Reed-Solomon FEC
- Complete communication flow diagrams
- Timing considerations
- Security considerations
- Example transactions

**Read this if you want to understand**:
- How OBDH communicates with TTC
- RF packet encoding/decoding
- Error correction mechanisms
- Protocol implementation details

---

## Quick Start Guide

### For New Developers

**Recommended Reading Order**:
1. Start with this README to understand the big picture
2. Read [Task Architecture](03-tasks-and-architecture.md) to understand the overall firmware structure
3. Read [Datapath](01-datapath.md) to understand how data flows through the system
4. Read [Interfaces](02-interfaces.md) and [Protocols](04-protocols.md) as needed for specific features

### For Debugging Issues

**Datapath/Buffer Issues** → [Datapath Documentation](01-datapath.md)
**Communication Errors** → [Interface Documentation](02-interfaces.md)
**Task Timing/Priority Issues** → [Task Architecture](03-tasks-and-architecture.md)
**Protocol Errors** → [Protocol Documentation](04-protocols.md)

### For Adding New Features

**New Telemetry Parameter** → [Datapath](01-datapath.md) + [Protocols](04-protocols.md)
**New Peripheral Device** → [Interfaces](02-interfaces.md)
**New Task** → [Task Architecture](03-tasks-and-architecture.md)
**Protocol Extension** → [Protocols](04-protocols.md)

---

## System Architecture Overview

### High-Level Block Diagram

```
┌─────────────────────────────────────────────────────────────┐
│                    TTC 2.0 Firmware                         │
├─────────────────────────────────────────────────────────────┤
│                                                             │
│  ┌───────────┐  ┌───────────┐  ┌───────────┐  ┌─────────┐ │
│  │   OBDH    │  │  Uplink   │  │ Downlink  │  │Sensors  │ │
│  │  Server   │  │  Manager  │  │  Manager  │  │  Read   │ │
│  │ Priority 5│  │ Priority 3│  │ Priority 3│  │   ...   │ │
│  └─────┬─────┘  └─────┬─────┘  └─────┬─────┘  └────┬────┘ │
│        │              │              │              │      │
│        │         ┌────▼────────────┬─▼────────┐    │      │
│        │         │ Uplink Buffer   │Downlink  │    │      │
│        │         │ (up_buf FIFO)   │Buffer    │    │      │
│        │         │                 │(down_buf)│    │      │
│        │         └─────────────────┴──────────┘    │      │
│        │                                            │      │
│        │         ┌───────────────────────────────┐ │      │
│        │         │    ttc_data_buf (Global)     │◄┘      │
│        │         │  - Telemetry data             │        │
│        │         │  - Configuration              │        │
│        │         └───────────────────────────────┘        │
│        │                                                   │
├────────┼───────────────────────────────────────────────────┤
│        │                                                   │
│   ┌────▼────┐      ┌─────────┐      ┌──────────┐         │
│   │   SPI   │      │  Radio  │      │  I2C     │         │
│   │  Slave  │      │  (SPI)  │      │ Devices  │         │
│   │  (DMA)  │      │         │      │          │         │
│   └────┬────┘      └────┬────┘      └────┬─────┘         │
└────────┼────────────────┼──────────────────┼──────────────┘
         │                │                  │
    ┌────▼────┐      ┌────▼────┐      ┌─────▼──────┐
    │  OBDH   │      │ Si446x  │      │ Antenna    │
    │Computer │      │ Radio   │      │ Power Sens │
    └─────────┘      └────┬────┘      └────────────┘
                          │
                     ┌────▼────┐
                     │ Ground  │
                     │ Station │
                     └─────────┘
```

---

## Key Concepts

### Data Flow

**Uplink Path** (Ground → Satellite OBDH):
```
RF Signal → Radio IC → Uplink Task → NGHam Decode → Uplink Buffer →
OBDH Server → SPI Slave → OBDH Computer
```

**Downlink Path** (Satellite OBDH → Ground):
```
OBDH Computer → SPI Slave → OBDH Server → Downlink Buffer →
Downlink Task → NGHam Encode → Radio IC → RF Signal
```

**Telemetry Path** (Sensors → OBDH):
```
Sensors → Read Sensors Task → ttc_data_buf → OBDH Server →
SPI Slave → OBDH Computer
```

---

### Task Priority Hierarchy

**Priority 5** (Highest): OBDH Server
- Critical for satellite command/control
- Must respond quickly to OBDH requests
- Preempts all other tasks

**Priority 3**: Uplink/Downlink Managers
- Important for RF communication
- Time-sensitive but less critical than OBDH
- Share CPU time with round-robin scheduling

**Priority 1-2**: Housekeeping Tasks
- Telemetry collection
- Heartbeat LED
- Watchdog reset
- Run when higher priority tasks are idle

---

### Synchronization Strategy

**Event Groups**: Task startup synchronization
- Ensures all hardware initialized before tasks run
- Single event bit: `TASK_STARTUP_DONE`

**Mutexes**: Radio hardware protection
- Prevents simultaneous TX/RX operations
- Uses FreeRTOS priority inheritance

**Critical Sections**: Shared data access
- Protects `ttc_data_buf` and packet buffers
- Kept short (<100 µs) to minimize blocking

---

## File Structure Reference

```
firmware/
├── main.c                           # Entry point, task creation
│
├── app/                             # Application Layer
│   ├── tasks/                       # FreeRTOS tasks
│   │   ├── startup.c               # System initialization
│   │   ├── obdh.c                  # OBDH communication
│   │   ├── uplink.c                # RF reception
│   │   ├── downlink.c              # RF transmission
│   │   ├── read_sensors.c          # Telemetry collection
│   │   └── ...
│   ├── structs/
│   │   ├── ttc_data.h/.c          # Main data structures
│   │   └── ...
│   └── libs/
│       └── ngham-1.0/              # NGHam protocol library
│
├── devices/                         # Device Abstraction Layer
│   ├── obdh/                       # OBDH interface
│   ├── radio/                      # Radio abstraction
│   ├── antenna/                    # Antenna control
│   ├── power_sensor/               # Power monitoring
│   └── ...
│
├── drivers/                         # Driver Layer
│   ├── spi/                        # SPI master driver
│   ├── spi_slave/                  # SPI slave with DMA
│   ├── i2c/                        # I2C driver
│   ├── uart/                       # UART driver
│   ├── gpio/                       # GPIO driver
│   ├── si446x/                     # Si446x radio IC
│   ├── ina22x/                     # INA22x power sensor
│   └── ...
│
├── system/                          # System Services
│   ├── system.c/h                  # System management
│   ├── cmdpr.c/h                   # CMDPR protocol
│   └── sys_log/                    # Debug logging
│
├── freertos/                        # FreeRTOS Kernel
├── hal/                             # MSP430 HAL
└── config/                          # Configuration
    ├── config.h                    # Feature configuration
    └── FreeRTOSConfig.h            # RTOS configuration
```

---

## Common Tasks and How-Tos

### Adding a New Telemetry Parameter

1. Add field to `ttc_data_t` in `firmware/app/structs/ttc_data.h`
2. Add parameter ID to CMDPR in `firmware/system/cmdpr.h`
3. Implement READ_PARAM handler in OBDH server task
4. Update sensor reading task if needed
5. Update this documentation

**See**: [Datapath](01-datapath.md), [Protocols](04-protocols.md)

---

### Adding a New Communication Interface

1. Implement driver in `firmware/drivers/`
2. Create device abstraction in `firmware/devices/`
3. Add initialization to startup task
4. Create/modify task to use the interface
5. Update this documentation

**See**: [Interfaces](02-interfaces.md), [Task Architecture](03-tasks-and-architecture.md)

---

### Creating a New Task

1. Create task file in `firmware/app/tasks/`
2. Implement task function with FreeRTOS signature
3. Add task creation in `main.c`
4. Set appropriate priority and stack size
5. Add startup synchronization
6. Update this documentation

**See**: [Task Architecture](03-tasks-and-architecture.md)

---

### Debugging Communication Issues

**SPI Issues**:
1. Verify clock polarity/phase configuration
2. Check chip select timing with oscilloscope
3. Enable sys_log debugging
4. Measure signal integrity

**I2C Issues**:
1. Verify 7-bit addressing (not 8-bit)
2. Check pull-up resistors (4.7kΩ)
3. Scan bus for device presence
4. Check ACK/NACK with logic analyzer

**RF Issues**:
1. Check RSSI values (should be > -110 dBm)
2. Verify NGHam decoding success rate
3. Test with known-good packets
4. Check radio initialization status

**See**: [Interfaces](02-interfaces.md), [Protocols](04-protocols.md)

---

## Performance Metrics

### Latency

| Path | Typical | Maximum | Notes |
|------|---------|---------|-------|
| OBDH Request → Response | 50 µs | 100 ms | Limited by 100ms task period |
| Uplink Packet → OBDH | 200 ms | 410 ms | Includes task periods |
| OBDH → Downlink TX | 150 ms | 660 ms | Includes encoding + TX time |

### Throughput

| Direction | Packet Rate | Data Rate | Limited By |
|-----------|-------------|-----------|------------|
| Downlink | 6.67 pkt/s | 1.5 KB/s | 150ms task period |
| Uplink | 3.33 pkt/s | 0.77 KB/s | 300ms task period |

### Resource Usage

| Resource | Usage | Total | Percentage |
|----------|-------|-------|------------|
| RAM (Stack) | 10-15 KB | 16 KB | 60-90% |
| RAM (Heap) | 8 KB | 16 KB | ~50% |
| CPU | 18.5% | 100% | ~19% |
| Flash | 40-50 KB | 128 KB | 30-40% |

**Note**: Values are approximate and may vary based on configuration

---

## Development Tools

### Recommended Tools

**IDE**: Code Composer Studio (CCS) or VS Code with MSP430 extension
**Debugger**: MSP-FET or equivalent JTAG debugger
**Serial Terminal**: PuTTY, screen, or minicom for UART logging
**Logic Analyzer**: Saleae, DSLogic, or oscilloscope for debugging
**RF Tools**: SDR receiver for testing RF communication

### Building the Firmware

```bash
# Using Code Composer Studio
# 1. Import project
# 2. Select target device (MSP430F5xxx)
# 3. Build project (Ctrl+B)

# Using command-line (msp430-gcc)
cd firmware/
make clean
make all
make flash
```

### Debugging Tips

**Enable UART Logging**:
```c
#define DEBUG_ENABLE  1  // In config.h
```

**Monitor Task Execution**:
```c
// Add to each task
sys_log_print("Task X running\n");
```

**Check Stack Usage**:
```c
UBaseType_t stack_high_water = uxTaskGetStackHighWaterMark(NULL);
// Lower values = more stack used
```

---

## Safety and Reliability

### Watchdog Timer

**Purpose**: Automatically reset system if software hangs
**Timeout**: 1-2 seconds
**Feed Interval**: 500 ms (watchdog reset task)

### Reset Handling

**Reset Causes Tracked**:
- Power-on reset
- Watchdog timeout
- Software reset
- Brownout

**Reset Counter**: Incremented on each reset, stored in `ttc_data_buf.reset_counter`

### Error Recovery

**Radio Failure**: Automatic reset and re-initialization (radio reset task)
**OBDH Communication Error**: Timeout and retry with exponential backoff
**Buffer Overflow**: Circular buffer overwrites oldest data

---

## Version History

**v1.0** (Latest):
- Initial stable release
- FreeRTOS task architecture
- CMDPR protocol implementation
- NGHam error correction
- Si446x radio support

**Future Enhancements**:
- Encryption/authentication
- SX127x radio support
- Advanced telemetry compression
- Dynamic task priority adjustment

---

## Contributing

When modifying the firmware or adding features:

1. **Update Code**: Implement changes following existing architecture
2. **Update Documentation**: Modify relevant markdown files in this folder
3. **Test Thoroughly**: Verify all tasks still function correctly
4. **Update Version**: Increment version in `config.h`
5. **Commit**: Use descriptive commit messages

---

## Related Resources

### External Documentation

- **FreeRTOS Documentation**: https://www.freertos.org/Documentation/
- **MSP430 Family Guide**: https://www.ti.com/lit/ug/slau208q/slau208q.pdf
- **Si446x Datasheet**: https://www.silabs.com/wireless/proprietary/ezradiopro-sub-ghz-ics
- **NGHam Protocol**: https://github.com/skagmo/ngham

### Internal Documentation

- Hardware schematics: `hardware/` directory
- Test procedures: `test/` directory
- Build instructions: `README.md` (project root)

---

## Support and Contact

For questions, issues, or contributions:

- **GitHub Issues**: Report bugs and request features
- **Project Repository**: https://github.com/spacelab-ufsc/ttc2
- **SpaceLab**: Federal University of Santa Catarina (UFSC)

---

## License

This firmware is part of the TTC 2.0 project developed by SpaceLab-UFSC.

---

## Document Information

**Last Updated**: 2025
**Authors**: Firmware development team
**Status**: Active maintenance
**Version**: 1.0

---

*This documentation is a living document. Please keep it updated as the firmware evolves.*
