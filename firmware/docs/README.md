# TTC 2.0 Firmware Documentation

Welcome to the TTC 2.0 firmware documentation for the STM32L476RG port.

## Quick Start

If you're new to the project, start with:
1. **[PORTING_GUIDE_STM32L476RG.md](PORTING_GUIDE_STM32L476RG.md)** - Complete porting guide and roadmap
2. **[FIRMWARE_ARCHITECTURE.md](FIRMWARE_ARCHITECTURE.md)** - System architecture overview

## Document Index

### Core Documentation

| Document | Description | Audience |
|----------|-------------|----------|
| **[PORTING_GUIDE_STM32L476RG.md](PORTING_GUIDE_STM32L476RG.md)** | Complete porting guide from MSP430F6659 to STM32L476RG | All developers |
| **[FIRMWARE_ARCHITECTURE.md](FIRMWARE_ARCHITECTURE.md)** | System architecture, layers, and design patterns | All developers |
| **[PIN_MAPPING_STM32L476RG.md](PIN_MAPPING_STM32L476RG.md)** | GPIO pin mapping and peripheral assignments | Hardware engineers |

### Technical Reference

| Document | Description | Audience |
|----------|-------------|----------|
| **[DATAPATH.md](DATAPATH.md)** | Data flow paths and buffer management | Software engineers |
| **[INTERFACES.md](INTERFACES.md)** | Hardware and software interface specifications | Software/Hardware engineers |
| **[TASKS.md](TASKS.md)** | FreeRTOS task descriptions and scheduling | Software engineers |

## Documentation Overview

### PORTING_GUIDE_STM32L476RG.md
**Purpose:** Comprehensive guide for porting the firmware

**Contains:**
- Hardware comparison (MSP430 vs STM32)
- Completed work summary
- Remaining work breakdown
- Implementation templates
- Testing strategy
- Development roadmap
- Success criteria

**When to read:** Before starting any development work

---

### FIRMWARE_ARCHITECTURE.md
**Purpose:** Understand the system architecture

**Contains:**
- Layer architecture diagram
- Module descriptions
- Memory map
- Configuration files
- Design patterns
- Resource usage estimates

**When to read:** When you need to understand how the firmware is organized

---

### PIN_MAPPING_STM32L476RG.md
**Purpose:** Map abstract GPIO pins to physical STM32 pins

**Contains:**
- Complete pin mapping table (GPIO_PIN_0-69 → PA0-PE5)
- Peripheral alternate functions
- SPI, I2C, UART pin assignments
- Hardware version detection pins
- Implementation notes

**When to read:** When working with GPIO or peripheral pin configuration

---

### DATAPATH.md
**Purpose:** Understand how data flows through the system

**Contains:**
- Uplink path (command reception)
- Downlink path (telemetry transmission)
- Telemetry collection path
- Inter-subsystem communication
- Buffer management
- Performance metrics

**When to read:** When implementing communication features or debugging data flow

---

### INTERFACES.md
**Purpose:** Reference for all hardware and software interfaces

**Contains:**
- SPI interface (radio communication)
- I2C interface (sensor bus)
- UART interfaces (debug, OBDH, EPS)
- GPIO assignments
- ADC channels
- Driver APIs
- Protocol specifications
- Timing diagrams

**When to read:** When implementing or debugging driver interfaces

---

### TASKS.md
**Purpose:** Understand FreeRTOS tasks and scheduling

**Contains:**
- All task descriptions
- Task priorities and stack sizes
- Task responsibilities
- Pseudocode examples
- Task communication (queues, semaphores)
- Memory usage
- Debugging techniques

**When to read:** When working with the application layer or debugging task behavior

---

## Port Status

**Current Status:** ~30% Complete

### ✅ Completed
- Low-level infrastructure (linker, startup)
- System layer (clocks, reset, initialization)
- HAL configuration
- Pin mapping
- Complete documentation

### ⏳ In Progress / Pending
- Driver layer (GPIO, SPI, I2C, UART, ADC, Flash, Watchdog)
- FreeRTOS port configuration
- Build system (Makefile/CMake)
- Device layer updates
- Testing and validation

See [PORTING_GUIDE_STM32L476RG.md](PORTING_GUIDE_STM32L476RG.md) for detailed status and roadmap.

## Development Workflow

### For New Developers

1. Read **PORTING_GUIDE_STM32L476RG.md** (sections 1-4)
2. Read **FIRMWARE_ARCHITECTURE.md** (understand the layers)
3. Set up development environment (see porting guide section 8.1)
4. Choose a driver to implement (see porting guide section 4.1)
5. Refer to **INTERFACES.md** for interface specifications
6. Implement driver following the template in porting guide section 5.1
7. Test using strategy from porting guide section 6

### For Hardware Designers

1. Read **PIN_MAPPING_STM32L476RG.md** for pin assignments
2. Read **INTERFACES.md** for electrical specifications
3. Verify peripheral alternate function compatibility
4. Check for pin conflicts

### For Integration Engineers

1. Read **FIRMWARE_ARCHITECTURE.md** for system overview
2. Read **DATAPATH.md** for data flow
3. Read **TASKS.md** for task scheduling
4. Read **INTERFACES.md** for subsystem protocols (OBDH, EPS)

## Additional Resources

### STM32L476RG Documentation
- [Datasheet DS10198](https://www.st.com/resource/en/datasheet/stm32l476rg.pdf)
- [Reference Manual RM0351](https://www.st.com/resource/en/reference_manual/rm0351-stm32l47xxx-stm32l48xxx-stm32l49xxx-and-stm32l4axxx-advanced-armbased-32bit-mcus-stmicroelectronics.pdf)
- [HAL User Manual UM1884](https://www.st.com/resource/en/user_manual/um1884-description-of-stm32l4l4-hal-and-lowlayer-drivers-stmicroelectronics.pdf)

### FreeRTOS Documentation
- [FreeRTOS Documentation](https://www.freertos.org/Documentation/RTOS_book.html)
- [ARM Cortex-M4F Port](https://www.freertos.org/RTOS-Cortex-M3-M4.html)

### Tools
- [ARM GCC Toolchain](https://developer.arm.com/tools-and-software/open-source-software/developer-tools/gnu-toolchain/gnu-rm)
- [OpenOCD](http://openocd.org/)
- [STM32CubeIDE](https://www.st.com/en/development-tools/stm32cubeide.html)

## Contributing

When updating documentation:

1. **Keep it current**: Update docs when code changes
2. **Be specific**: Include code examples and diagrams
3. **Cross-reference**: Link to related documents
4. **Update revision history**: Add entry at bottom of each document
5. **Review**: Have another team member review changes

## Support

For questions or issues:
- **GitHub Repository**: https://github.com/spacelab-ufsc/ttc2
- **Issues**: Create an issue on GitHub
- **Documentation Issues**: Tag with `documentation` label

## Revision History

| Version | Date | Author | Description |
|---------|------|--------|-------------|
| 1.0 | 2024-11-18 | Port Team | Initial documentation package for STM32 port |

---

**Last Updated:** 2024-11-18

**Documentation Status:** ✅ COMPLETE
