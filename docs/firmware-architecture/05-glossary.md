# TTC 2.0 Firmware Glossary and Terminology

## Overview

This glossary provides definitions for technical terms, acronyms, and concepts used throughout the TTC 2.0 firmware documentation.

---

## A

### ADC (Analog-to-Digital Converter)
Hardware peripheral that converts analog voltage signals to digital values. Used in the TTC firmware for temperature sensing and voltage monitoring.

**Example**: Reading the internal temperature sensor via 12-bit ADC

---

### ACK (Acknowledgment)
Positive response indicating successful receipt or processing of a command. In CMDPR protocol, represented by `0x00`.

**Opposite**: NACK (Negative Acknowledgment, `0xFF`)

---

### Antenna Deployment
Process of mechanically extending antenna elements after satellite deployment from rocket. Typically delayed 45+ minutes to ensure satellite has separated from launch vehicle.

**Related Task**: Antenna Deployment Task

---

## B

### Baudrate
Data transmission rate measured in bits per second (bps). Common values in TTC firmware:
- UART debug: 115200 bps
- Radio RF: 1200-19200 bps

---

### BER (Bit Error Rate)
Ratio of incorrectly received bits to total transmitted bits. NGHam protocol reduces BER through error correction.

**Example**: BER of 10^-3 (1 error per 1000 bits)

---

### Blocking Call
Function that waits (blocks) until operation completes or timeout occurs. Allows other FreeRTOS tasks to run while waiting.

**Example**: `radio_recv(buffer, 256, 1000)` blocks up to 1000 ms

---

### Buffer Overflow
Condition when more data is written to a buffer than its capacity. TTC uses circular buffers that overwrite oldest data.

---

## C

### CMDPR (Command Processor)
Custom protocol for communication between TTC and OBDH over SPI slave interface. Uses 0x7E preamble byte.

**Commands**: READ_PARAM, WRITE_PARAM, TRANSMIT_PACKET, READ_FIRST_PACKET

**See**: [Protocol Documentation](04-protocols.md)

---

### Circular FIFO (First-In-First-Out)
Buffer structure where write pointer wraps around to beginning when reaching end. Oldest data overwritten if buffer full.

**TTC Implementation**: 5 packet slots, 230 bytes each

---

### Critical Section
Code region where interrupts are disabled to ensure atomic execution. Used to protect shared data from concurrent access.

```c
taskENTER_CRITICAL();
// Protected code
taskEXIT_CRITICAL();
```

---

### CRC (Cyclic Redundancy Check)
Error-detection code used to verify data integrity. NGHam protocol includes CRC for additional reliability.

---

### CubeSat
Type of miniaturized satellite made up of 10×10×10 cm cubic units. TTC 2.0 designed for CubeSat missions.

---

## D

### DMA (Direct Memory Access)
Hardware feature that transfers data between peripherals and memory without CPU intervention. Used in SPI slave for efficient OBDH communication.

**Benefits**: Reduced CPU load, deterministic timing

---

### Downlink
Communication path from satellite to ground station. TTC transmits packets via RF.

**Buffer**: `down_buf` in `ttc_data_t`

**Opposite**: Uplink (ground to satellite)

---

## E

### ECC (Error-Correcting Code)
Coding scheme that detects and corrects transmission errors. NGHam uses Reed-Solomon ECC.

---

### EPS (Electrical Power System)
Satellite subsystem managing solar panels, batteries, and power distribution. TTC Module 1 variant communicates with EPS.

---

### Event Group
FreeRTOS synchronization primitive using bit flags. TTC uses for startup synchronization.

**Example**: `TASK_STARTUP_DONE` bit set when initialization complete

---

## F

### FEC (Forward Error Correction)
Error correction applied by transmitter without requiring retransmission. NGHam provides FEC via Reed-Solomon coding.

**Advantage**: Works on one-way communication links

---

### FIFO (First-In-First-Out)
Queue data structure where first element added is first removed. Used for packet buffering.

**See**: Circular FIFO

---

### FreeRTOS
Real-time operating system kernel providing task scheduling, synchronization, and memory management.

**Version**: Configured for MSP430 platform
**Tick Rate**: 1000 Hz (1 ms tick)

---

## G

### GPIO (General-Purpose Input/Output)
Digital pins that can be configured as input or output. Used for LEDs, chip select, interrupt signals.

**Example**: Radio NIRQ pin (interrupt request)

---

### Ground Station
Earth-based RF communication station for satellite uplink/downlink. Sends commands and receives telemetry.

---

## H

### HAL (Hardware Abstraction Layer)
Software layer providing generic interface to hardware peripherals, hiding platform-specific details.

**Location**: `firmware/hal/`

---

### Heartbeat
Periodic signal (LED blink) indicating system is operational. TTC blinks LED every 1 second.

---

### Heap
Memory pool for dynamic allocation in FreeRTOS. Used for task control blocks, queues, etc.

**TTC Heap Size**: ~8 KB

---

## I

### I2C (Inter-Integrated Circuit)
Two-wire serial communication protocol for short-distance device communication. TTC uses for antenna, sensors.

**Clock Speeds**: 100 kHz (standard), 400 kHz (fast)
**Addressing**: 7-bit slave addresses

---

### Interleaving
Process of reordering data to spread burst errors across multiple codewords. Used in NGHam to improve error correction.

---

### ISR (Interrupt Service Routine)
Function automatically called by hardware when interrupt occurs. Should be short and fast.

**Example**: UART receive interrupt

---

## L

### Latency
Time delay between event and response. Key metrics in TTC:
- OBDH request → response: <100 ms
- Uplink packet → OBDH: ~200-410 ms

---

## M

### MSP430
16-bit microcontroller family by Texas Instruments. Ultra-low-power, commonly used in embedded systems.

**TTC Platform**: MSP430F5xxx series
**Clock**: 32 MHz

---

### Mutex (Mutual Exclusion)
FreeRTOS synchronization primitive ensuring only one task accesses resource at a time.

**TTC Usage**: Radio hardware protection (prevents simultaneous TX/RX)

---

## N

### NACK (Negative Acknowledgment)
Response indicating failure or error. In CMDPR protocol, represented by `0xFF`.

**Causes**: Invalid command, buffer full, parameter out of range

---

### NGHam (Next Generation Ham)
Amateur radio packet protocol with forward error correction. Uses Reed-Solomon coding and interleaving.

**Location**: `firmware/app/libs/ngham-1.0/`

**See**: [Protocol Documentation](04-protocols.md)

---

### NIRQ (Not Interrupt Request)
Active-low interrupt signal from Si446x radio. Low when packet received or other event occurs.

---

## O

### OBDH (On-Board Data Handling)
Satellite's main computer responsible for mission control, data processing, and subsystem coordination. Communicates with TTC via SPI.

---

## P

### Packet
Unit of data transmission containing header and payload. TTC supports up to 230-byte packets.

---

### Parameter
Named telemetry or configuration value in CMDPR protocol. Examples: voltage, temperature, reset counter.

**Access**: READ_PARAM, WRITE_PARAM commands

---

### Parity
Error-detection scheme adding extra bit(s) based on data. UART can use odd, even, or no parity.

---

### PER (Packet Error Rate)
Ratio of incorrectly received packets to total transmitted packets.

**NGHam Performance**: PER < 10^-6 at BER 10^-3

---

### Polling
Repeatedly checking status until condition met. Less efficient than interrupts but simpler.

**Example**: Checking `radio_available()` in uplink task

---

### Preemptive Scheduling
Scheduling where higher priority task immediately interrupts lower priority task. Used by FreeRTOS.

**Opposite**: Cooperative scheduling (tasks must yield)

---

### Priority
Numeric value indicating task importance. Higher priority tasks run first.

**TTC Range**: 0 (lowest) to 5 (highest)
**Example**: OBDH Server = Priority 5

---

### Priority Inheritance
Mechanism where low-priority task holding mutex temporarily inherits priority of waiting high-priority task. Prevents priority inversion.

---

### Priority Inversion
Problem where high-priority task blocked by low-priority task holding mutex. Solved by priority inheritance.

---

## R

### Reed-Solomon
Error-correcting code capable of correcting multiple symbol errors. Used in NGHam protocol.

**Parameters**: RS(255, 223) - can correct up to 16 byte errors

---

### Reset Cause
Reason for last system reset (power-on, watchdog, software, brownout). Tracked in `ttc_data_buf.last_reset_cause`.

---

### Round-Robin
Scheduling where equal-priority tasks share CPU time in circular fashion. Used by FreeRTOS for same-priority tasks.

---

### RSSI (Received Signal Strength Indicator)
Measurement of RF signal power at receiver. Typically in dBm (decibels relative to 1 milliwatt).

**Good Signal**: > -90 dBm
**Weak Signal**: -90 to -110 dBm
**Marginal**: < -110 dBm

---

### RTOS (Real-Time Operating System)
Operating system designed for time-critical applications with deterministic task scheduling.

**TTC RTOS**: FreeRTOS

---

## S

### SDN (Shutdown)
Control pin on Si446x radio for power-down and hardware reset. Active-high.

---

### Semaphore
Synchronization primitive for signaling between tasks or protecting resources. Similar to mutex but allows counting.

**FreeRTOS Types**: Binary semaphore, counting semaphore, mutex

---

### SPI (Serial Peripheral Interface)
Four-wire synchronous serial protocol for high-speed communication. Requires SCLK, MOSI, MISO, CS.

**TTC Uses**:
- Master: Radio IC, flash memory
- Slave: OBDH communication

**Modes**: Mode 0-3 (different clock polarity/phase)

---

### Stack
Memory region allocated for each FreeRTOS task. Stores local variables, return addresses, context.

**TTC Sizes**:
- OBDH Server: 2000 bytes
- Uplink/Downlink: 2000 bytes each
- Other tasks: 500-1000 bytes

**Overflow**: Detected by FreeRTOS stack overflow hook

---

### Startup Task
One-shot FreeRTOS task that initializes all hardware/software then suspends. Sets `TASK_STARTUP_DONE` event flag.

---

### Sync Word
Fixed bit pattern used to identify start of packet. Helps receiver synchronize to transmitted data.

**NGHam**: 4-byte sync word after preamble

---

## T

### Task
Independent thread of execution in FreeRTOS with own stack and priority. TTC has 13+ tasks.

**Examples**: OBDH Server, Uplink Manager, Downlink Manager

---

### Telemetry
Automated measurement and transmission of data from remote source. TTC collects voltage, current, temperature, etc.

**Storage**: `ttc_data_buf` global structure

---

### Tick
FreeRTOS time unit, typically 1 ms. Used for task delays and timeouts.

**TTC Rate**: 1000 Hz (1 ms per tick)

---

### Throughput
Amount of data successfully transferred per unit time.

**TTC Downlink**: ~1.5 KB/s
**TTC Uplink**: ~0.77 KB/s

---

### Timeout
Maximum time to wait for operation before giving up. Prevents infinite blocking.

**Example**: `radio_recv(buf, 256, 1000)` times out after 1000 ms

---

### TTC (Telemetry, Tracking, and Command)
Satellite subsystem responsible for RF communication with ground and interfacing with OBDH.

**TTC 2.0**: Second-generation module by SpaceLab-UFSC

---

## U

### UART (Universal Asynchronous Receiver/Transmitter)
Two-wire asynchronous serial protocol. Simpler than SPI, commonly used for debugging.

**TTC Use**: Debug logging via sys_log (115200 baud, 8N1)

**Pins**: TX (transmit), RX (receive), GND

---

### Uplink
Communication path from ground station to satellite. TTC receives packets via RF.

**Buffer**: `up_buf` in `ttc_data_t`

**Opposite**: Downlink (satellite to ground)

---

## V

### VHF (Very High Frequency)
Radio frequency band 30-300 MHz. Often used for satellite uplink.

**Example**: 145 MHz amateur radio band

---

### UHF (Ultra High Frequency)
Radio frequency band 300 MHz - 3 GHz. Often used for satellite downlink.

**Example**: 435 MHz amateur radio band

---

## W

### Watchdog Timer
Hardware timer that resets system if not periodically "fed". Protects against software hangs.

**TTC Timeout**: 1-2 seconds
**Feed Interval**: 500 ms (watchdog reset task)

---

## Common Abbreviations

| Abbreviation | Full Term |
|--------------|-----------|
| ACK | Acknowledgment |
| ADC | Analog-to-Digital Converter |
| BER | Bit Error Rate |
| CMDPR | Command Processor |
| CPU | Central Processing Unit |
| CRC | Cyclic Redundancy Check |
| CS | Chip Select |
| DMA | Direct Memory Access |
| ECC | Error-Correcting Code |
| EPS | Electrical Power System |
| FEC | Forward Error Correction |
| FIFO | First-In-First-Out |
| GPIO | General-Purpose Input/Output |
| HAL | Hardware Abstraction Layer |
| I2C | Inter-Integrated Circuit |
| IC | Integrated Circuit |
| ISR | Interrupt Service Routine |
| MISO | Master In, Slave Out |
| MOSI | Master Out, Slave In |
| MSP | Mixed Signal Processor |
| NACK | Negative Acknowledgment |
| NGHam | Next Generation Ham |
| NIRQ | Not Interrupt Request |
| OBDH | On-Board Data Handling |
| PER | Packet Error Rate |
| RF | Radio Frequency |
| RSSI | Received Signal Strength Indicator |
| RTOS | Real-Time Operating System |
| RX | Receive |
| SCLK | Serial Clock |
| SDN | Shutdown |
| SPI | Serial Peripheral Interface |
| TTC | Telemetry, Tracking, and Command |
| TX | Transmit |
| UART | Universal Asynchronous Receiver/Transmitter |
| UHF | Ultra High Frequency |
| VHF | Very High Frequency |

---

## Units and Conventions

### Electrical Units
- **V** - Volt (voltage)
- **mV** - Millivolt (1/1000 V)
- **A** - Ampere (current)
- **mA** - Milliampere (1/1000 A)
- **W** - Watt (power)
- **mW** - Milliwatt (1/1000 W)
- **dBm** - Decibels relative to 1 milliwatt (power, logarithmic)

### Time Units
- **s** - Second
- **ms** - Millisecond (1/1000 s)
- **µs** or **us** - Microsecond (1/1,000,000 s)
- **Hz** - Hertz (cycles per second)
- **kHz** - Kilohertz (1000 Hz)
- **MHz** - Megahertz (1,000,000 Hz)

### Data Units
- **B** - Byte (8 bits)
- **KB** - Kilobyte (1000 or 1024 bytes, context-dependent)
- **bps** - Bits per second
- **kbps** - Kilobits per second (1000 bps)

### Memory Addressing
- **0x** prefix - Hexadecimal number (e.g., 0x7E = 126 decimal)
- **0b** prefix - Binary number (e.g., 0b11111110 = 254 decimal)

---

## Naming Conventions

### Code Style

**Functions**: `lowercase_with_underscores`
```c
int spi_init(spi_port_t port, uint32_t speed);
```

**Types**: `lowercase_with_underscores_t` (suffix)
```c
typedef struct { ... } ttc_data_t;
```

**Constants/Macros**: `UPPERCASE_WITH_UNDERSCORES`
```c
#define TASK_STARTUP_DONE  0x01
```

**Global Variables**: `lowercase_with_underscores_suffix`
```c
ttc_data_t ttc_data_buf;
```

---

## Related Documentation

- [README](README.md) - Documentation overview
- [Datapath](01-datapath.md) - Data structures and flow
- [Interfaces](02-interfaces.md) - Communication interfaces
- [Tasks](03-tasks-and-architecture.md) - Task architecture
- [Protocols](04-protocols.md) - Communication protocols

---

## Document Information

**Last Updated**: 2025
**Purpose**: Reference guide for technical terminology
**Audience**: Developers, students, and contributors

---

*This glossary is maintained alongside the main documentation. Please add new terms as they are introduced.*
