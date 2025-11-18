# TTC 2.0 Porting Guide: MSP430F6659 to STM32L476RG

## Executive Summary

This document provides a comprehensive guide for porting the TTC 2.0 firmware from Texas Instruments MSP430F6659 to STMicroelectronics STM32L476RG microcontroller.

**Status:** Partial port completed - Low-level infrastructure and documentation

**Completion:** ~30% (Low-level complete, drivers require implementation)

**Target Date:** TBD

---

## Table of Contents

1. [Overview](#1-overview)
2. [Hardware Comparison](#2-hardware-comparison)
3. [Completed Work](#3-completed-work)
4. [Remaining Work](#4-remaining-work)
5. [Implementation Details](#5-implementation-details)
6. [Testing Strategy](#6-testing-strategy)
7. [Known Issues](#7-known-issues)
8. [Next Steps](#8-next-steps)

---

## 1. Overview

### 1.1 Motivation for Port

**Reasons for porting to STM32L476RG:**

1. **Performance**: 80 MHz ARM Cortex-M4F vs 32 MHz MSP430
2. **Memory**: 128 KB RAM (vs 64 KB) and 1 MB Flash (vs 512 KB)
3. **FPU**: Hardware floating-point unit for sensor calculations
4. **Availability**: Better supply chain and component availability
5. **Ecosystem**: Larger community and development tools
6. **Power Efficiency**: STM32L4 series optimized for low power
7. **Peripherals**: More advanced DMA and peripheral features

### 1.2 Port Strategy

The port follows a **bottom-up approach**:

1. **Low-level** (COMPLETE): Linker, startup, HAL configuration
2. **System layer** (COMPLETE): Clocks, system initialization
3. **Driver layer** (PENDING): GPIO, SPI, I2C, UART, etc.
4. **Device layer** (PENDING): Radio, sensors, interfaces
5. **Application layer** (NO CHANGES): Tasks and protocols
6. **Testing** (PENDING): Validation and verification

---

## 2. Hardware Comparison

### 2.1 Microcontroller Specifications

| Feature | MSP430F6659 | STM32L476RG | Improvement |
|---------|-------------|-------------|-------------|
| **Architecture** | 16-bit MSP430X | 32-bit ARM Cortex-M4F | 2x wider |
| **Clock Speed** | 32 MHz | 80 MHz | 2.5x faster |
| **SRAM** | 16 KB + 48 KB | 128 KB | 2x larger |
| **Flash** | 512 KB | 1024 KB | 2x larger |
| **FPU** | None | Single precision | New feature |
| **Package** | 100-pin LQFP | 64-pin LQFP | Smaller |
| **GPIO Pins** | 87 | 51 | Fewer (consideration) |
| **SPI** | 4 (USCI) | 3 dedicated | Similar |
| **I2C** | 4 (USCI) | 3 dedicated | Similar |
| **UART** | 4 (USCI) | 3 + 2 LPUART | Similar |
| **ADC** | 2x 12-bit | 3x 12-bit | More channels |
| **DMA** | 8 channels | 14 channels | 75% more |
| **Timers** | 8 | 11 | More timers |
| **Power (Active)** | ~5 mA @ 3.3V | ~1.2 mA @ 3.3V | 4x better |
| **Power (Standby)** | ~2 µA | ~0.4 µA | 5x better |
| **Price (1k qty)** | ~$8-10 | ~$6-8 | Lower cost |

### 2.2 Memory Map Comparison

#### MSP430F6659 Memory Map
```
0x0000   ┌─────────────┐
         │ SFR/Periph  │
0x0200   ├─────────────┤
         │             │
0x2400   ├─────────────┤
         │ RAM (16KB)  │
0x6400   ├─────────────┤
         │             │
0x8000   ├─────────────┤
         │ Flash       │
         │  (512 KB)   │
0xFFFFF  └─────────────┘
```

#### STM32L476RG Memory Map
```
0x0000 0000  ┌─────────────┐
             │             │
0x0800 0000  ├─────────────┤
             │ Flash (1MB) │
0x0810 0000  ├─────────────┤
             │             │
0x1FFF 0000  ├─────────────┤
             │ System Mem  │
0x2000 0000  ├─────────────┤
             │SRAM1 (96KB) │
0x2001 8000  ├─────────────┤
             │SRAM2 (32KB) │
0x2002 0000  ├─────────────┤
             │             │
0x4000 0000  ├─────────────┤
             │ Peripherals │
0x5000 0000  └─────────────┘
```

---

## 3. Completed Work

### 3.1 Low-Level Infrastructure ✓

#### Linker Script
**File:** `/firmware/STM32L476RGTx_FLASH.ld`

**Status:** ✅ COMPLETE

**Details:**
- Defined memory regions (Flash, RAM1, RAM2)
- Configured vector table location
- Set up stack and heap sizes
- Created proper section placement

#### Startup Code
**File:** `/firmware/startup_stm32l476xx.s`

**Status:** ✅ COMPLETE

**Details:**
- ARM assembly startup routine
- Initializes stack pointer
- Copies .data section from Flash to RAM
- Zeros .bss section
- Calls SystemInit and main()
- Defines all interrupt vectors (96 handlers)

#### System Initialization
**File:** `/firmware/system/system_stm32l4xx.c`

**Status:** ✅ COMPLETE

**Details:**
- SystemInit() function
- SystemCoreClock variable
- SystemCoreClockUpdate() function
- FPU enablement
- Vector table relocation

### 3.2 System Layer ✓

#### Clock Configuration
**File:** `/firmware/system/clocks_stm32.c`

**Status:** ✅ COMPLETE (Functional replacement)

**Configuration:**
- MSI → PLL → 80 MHz SYSCLK
- AHB: 80 MHz (no prescaler)
- APB1: 80 MHz (no prescaler)
- APB2: 80 MHz (no prescaler)

**Changes from MSP430:**
```c
/* MSP430: UCS + FLL */
UCS_initFLLSettle(32768, 976);  /* 32 MHz from 32 kHz */

/* STM32: RCC + PLL */
/* MSI 4MHz * 40 / 2 = 80 MHz */
RCC_PLLCFGR = PLLM(1) | PLLN(40) | PLLR(2) | PLLSRC_MSI;
```

#### System Functions
**File:** `/firmware/system/system_stm32.c`

**Status:** ✅ COMPLETE (Functional replacement)

**Functions:**
- `system_reset()`: Uses NVIC instead of PMM
- `system_get_reset_cause()`: Reads RCC->CSR instead of SYSRSTIV
- `system_reset_count()`: Updated flash address
- Time management: No changes needed
- CRC8 calculation: No changes needed

### 3.3 HAL Configuration ✓

#### HAL Configuration Header
**File:** `/firmware/config/stm32l4xx_hal_conf.h`

**Status:** ✅ COMPLETE

**Enabled Modules:**
- HAL_CORTEX_MODULE_ENABLED
- HAL_DMA_MODULE_ENABLED
- HAL_FLASH_MODULE_ENABLED
- HAL_GPIO_MODULE_ENABLED
- HAL_RCC_MODULE_ENABLED
- (Others can be enabled as needed)

#### Main Header
**File:** `/firmware/config/stm32l4xx.h`

**Status:** ✅ COMPLETE (Minimal definitions)

**Contains:**
- STM32L476xx device selection
- Basic RCC register definitions
- Core Cortex-M4 includes

### 3.4 Pin Mapping ✓

#### Pin Mapping Documentation
**File:** `/firmware/docs/PIN_MAPPING_STM32L476RG.md`

**Status:** ✅ COMPLETE

**Contains:**
- Complete mapping table (GPIO_PIN_0 to GPIO_PIN_69)
- Peripheral alternate function assignments
- Special pin notes (SWD, USB, etc.)

#### Pin Mapping Header
**File:** `/firmware/config/pin_map_stm32l476rg.h`

**Status:** ✅ COMPLETE

**Contains:**
- `stm32_pin_map[]` array
- Helper functions for port address lookup
- Inline functions for performance

### 3.5 Documentation ✓

All documentation complete:

1. **FIRMWARE_ARCHITECTURE.md** ✅
   - System architecture diagram
   - Layer descriptions
   - Memory map
   - Resource usage estimates

2. **DATAPATH.md** ✅
   - Uplink/downlink data flows
   - Telemetry collection
   - Inter-subsystem communication
   - Buffer management

3. **INTERFACES.md** ✅
   - Hardware interfaces (SPI, I2C, UART, GPIO, ADC)
   - Software APIs
   - External subsystem protocols
   - Timing diagrams

4. **TASKS.md** ✅
   - All FreeRTOS task descriptions
   - Task priorities and stack sizes
   - Task interactions
   - Scheduling details

5. **PIN_MAPPING_STM32L476RG.md** ✅
   - Complete pin mapping table
   - Alternate functions
   - Implementation notes

6. **PORTING_GUIDE_STM32L476RG.md** ✅ (This document)

---

## 4. Remaining Work

### 4.1 Critical Path Items

#### Priority 1: Driver Layer (REQUIRED)

These drivers must be implemented for the firmware to compile and run:

**GPIO Driver** ⏳ NOT STARTED
- File: `/firmware/drivers/gpio/gpio.c`
- Replace MSP430 GPIO HAL calls with STM32 HAL
- Use pin mapping table to translate abstract pins
- Estimated effort: 8-12 hours

**SPI Driver** ⏳ NOT STARTED
- File: `/firmware/drivers/spi/spi.c`
- Replace USCI_A/B with STM32 SPI HAL
- Configure DMA for large transfers
- Estimated effort: 12-16 hours

**I2C Driver** ⏳ NOT STARTED
- File: `/firmware/drivers/i2c/i2c.c`
- Replace USCI_B with STM32 I2C HAL
- Implement error recovery and bus reset
- Estimated effort: 12-16 hours

**UART Driver** ⏳ NOT STARTED
- File: `/firmware/drivers/uart/uart.c`
- Replace USCI_A with STM32 USART HAL
- Add interrupt-driven RX
- Estimated effort: 8-12 hours

**ADC Driver** ⏳ NOT STARTED
- File: `/firmware/drivers/adc/adc.c`
- Replace MSP430 ADC with STM32 ADC HAL
- Configure sampling time and channels
- Estimated effort: 6-8 hours

**Flash Driver** ⏳ NOT STARTED
- File: `/firmware/drivers/flash/flash.c`
- Replace MSP430 flash with STM32 flash HAL
- Update erase/write sequences (64-bit words)
- Estimated effort: 8-10 hours

**Watchdog Driver** ⏳ NOT STARTED
- File: `/firmware/drivers/wdt/wdt.c`
- Replace WDT_A with STM32 IWDG
- Configure prescaler for 1.6s timeout
- Estimated effort: 4-6 hours

**ISR Handler** ⏳ NOT STARTED
- File: `/firmware/drivers/isr/isr.c`
- Update interrupt handlers for STM32 NVIC
- Use HAL callback mechanism
- Estimated effort: 6-8 hours

**Total Driver Layer Effort:** ~64-88 hours (~2-3 weeks for 1 developer)

#### Priority 2: FreeRTOS Port (REQUIRED)

**FreeRTOS Configuration** ⏳ PARTIALLY COMPLETE
- File: `/firmware/config/FreeRTOSConfig.h`
- Update for ARM Cortex-M4F
- Configure SysTick timer
- Enable FPU support
- Estimated effort: 2-4 hours

**FreeRTOS Port Files** ⏳ NOT STARTED
- Delete: `/firmware/freertos/portable/CCS/MSP430X/`
- Add: ARM Cortex-M4F port from FreeRTOS distribution
- Files: `port.c`, `portmacro.h`
- Estimated effort: 2 hours (copy from FreeRTOS)

**Total FreeRTOS Effort:** ~4-6 hours

#### Priority 3: Build System (REQUIRED)

**Makefile/CMake** ⏳ NOT STARTED
- Create GCC-based build system
- Define compiler flags for Cortex-M4F
- Include paths for STM32 HAL
- Linker script integration
- Estimated effort: 8-16 hours

**Total Build System Effort:** ~8-16 hours

### 4.2 Medium Priority Items

#### STM32 HAL Library Integration
**Status:** ⏳ NOT STARTED

**Required:**
- Download STM32CubeL4 package from ST
- Copy HAL drivers to `/firmware/hal/STM32L4xx_HAL_Driver/`
- Copy CMSIS headers to `/firmware/hal/CMSIS/`
- Update include paths

**Estimated effort:** 2-4 hours

#### Device Layer Updates
**Status:** ⏳ NOT STARTED (depends on driver layer)

Most device drivers should work with minimal changes since they use the driver layer abstraction. However, some tweaks may be needed:

- Radio drivers (Si446x, SX127x): Update GPIO interrupt handling
- Sensor drivers (INA22x, TMP102): Verify I2C timing
- Media driver: Update flash interface calls

**Estimated effort:** 8-12 hours

### 4.3 Low Priority / Optional Items

#### Power Management
- Implement STM32 low-power modes
- Configure Stop/Standby modes
- Optimize current consumption

#### DMA Integration
- Add DMA support to SPI driver
- Add DMA support to UART driver
- Improve throughput and reduce CPU load

#### Advanced Features
- Enable MPU (Memory Protection Unit)
- Implement secure boot
- Add dual-bank flash support

---

## 5. Implementation Details

### 5.1 Driver Implementation Template

When porting a driver, follow this pattern:

#### Example: GPIO Driver Port

**Step 1: Review MSP430 Implementation**
```c
/* MSP430 version */
#include <hal/gpio.h>

int gpio_init(gpio_pin_t pin, gpio_config_t config)
{
    uint8_t msp_port, msp_pin;
    /* Map abstract pin to MSP430 port/pin */
    ...
    /* Use MSP430 HAL */
    GPIO_setAsOutputPin(msp_port, msp_pin);
    return 0;
}
```

**Step 2: Create STM32 Version**
```c
/* STM32 version */
#include <config/stm32l4xx.h>
#include <config/pin_map_stm32l476rg.h>

int gpio_init(gpio_pin_t pin, gpio_config_t config)
{
    /* Get STM32 port/pin from mapping table */
    stm32_gpio_map_t mapping = stm32_pin_map[pin];

    /* Enable GPIO clock */
    RCC->AHB2ENR |= (1 << mapping.port);

    /* Get GPIO port base address */
    GPIO_TypeDef *GPIOx = (GPIO_TypeDef*)stm32_gpio_get_port_base(mapping.port);

    /* Configure mode */
    if (config.mode == GPIO_MODE_OUTPUT) {
        GPIOx->MODER &= ~(0x3 << (mapping.pin * 2));
        GPIOx->MODER |= (0x1 << (mapping.pin * 2));  /* Output */
    } else {
        GPIOx->MODER &= ~(0x3 << (mapping.pin * 2));  /* Input */
    }

    return 0;
}
```

### 5.2 Recommended Porting Order

1. **GPIO** (foundation for everything else)
2. **SPI** (needed for radio)
3. **UART** (needed for debug and OBDH/EPS)
4. **I2C** (needed for sensors)
5. **Flash** (needed for persistence)
6. **Watchdog** (needed for reliability)
7. **ADC** (optional, lower priority)
8. **ISR** (integrate with above drivers)

### 5.3 Testing Each Driver

For each driver, create a simple test:

```c
/* Test GPIO */
void test_gpio(void)
{
    gpio_config_t conf = {.mode = GPIO_MODE_OUTPUT};
    gpio_init(GPIO_PIN_0, conf);

    while (1) {
        gpio_toggle(GPIO_PIN_0);
        delay_ms(500);
    }
}
```

---

## 6. Testing Strategy

### 6.1 Unit Testing

Test each driver independently:

1. **GPIO**: Toggle LED, read button
2. **SPI**: Loopback test (MOSI → MISO)
3. **I2C**: Scan for devices
4. **UART**: Echo test
5. **ADC**: Read VREFINT
6. **Flash**: Write/read/erase cycle
7. **Watchdog**: Verify timeout

### 6.2 Integration Testing

Test driver interactions:

1. **Radio**: Initialize via SPI, toggle GPIO reset
2. **Sensors**: Read via I2C, log via UART
3. **OBDH**: Send/receive packets via UART

### 6.3 System Testing

Full firmware validation:

1. **Boot**: Verify clean startup
2. **Tasks**: Confirm all tasks running
3. **Uplink**: Receive and decode packet
4. **Downlink**: Encode and transmit packet
5. **Telemetry**: Read all sensors
6. **Persistence**: Reset counter survives reboot
7. **Watchdog**: System recovers from hang

---

## 7. Known Issues and Considerations

### 7.1 Pin Count Limitation

**Issue:** STM32L476RG (64-pin) has fewer GPIOs than MSP430F6659 (100-pin)

**Solution:**
- GPIO_PIN_0 to GPIO_PIN_69 maps to 70 pins
- STM32L476RG LQFP64 has 51 GPIO pins
- **Impact:** May need to use alternate package (LQFP100) or reduce pin usage

**Recommendation:** Review actual pin usage in application. Many abstract pins may be unused.

### 7.2 Peripheral Differences

| Feature | MSP430 | STM32 | Impact |
|---------|--------|-------|--------|
| **SPI NSS** | Software | Hardware or Software | Use software (GPIO) for compatibility |
| **I2C Clock Stretch** | Limited | Full support | Better compatibility |
| **UART Hardware Flow** | Limited | Full support | Can enable if needed |
| **Flash Write** | Byte/Word | 64-bit Double Word | Update flash driver |

### 7.3 Endianness

Both MSP430 and ARM Cortex-M4 are **little-endian**, so no byte-swapping needed.

### 7.4 Toolchain Differences

**MSP430:**
- Compiler: TI CCS or GCC (msp430-elf-gcc)
- Intrinsics: `__enable_interrupt()`, `__disable_interrupt()`

**STM32:**
- Compiler: ARM GCC (arm-none-eabi-gcc)
- Intrinsics: `__enable_irq()`, `__disable_irq()`

**Solution:** Abstract interrupt control:
```c
#ifdef MSP430
  #define ENTER_CRITICAL()  __disable_interrupt()
  #define EXIT_CRITICAL()   __enable_interrupt()
#elif STM32
  #define ENTER_CRITICAL()  __disable_irq()
  #define EXIT_CRITICAL()   __enable_irq()
#endif
```

Or use FreeRTOS critical sections:
```c
taskENTER_CRITICAL();
/* Critical section */
taskEXIT_CRITICAL();
```

---

## 8. Next Steps

### 8.1 Immediate Actions

1. **Obtain STM32CubeL4 HAL**
   - Download from ST website
   - Extract HAL drivers and CMSIS
   - Integrate into project

2. **Set Up Build Environment**
   - Install ARM GCC toolchain
   - Install OpenOCD or STM32CubeProgrammer
   - Create Makefile or CMakeLists.txt

3. **Hardware Preparation**
   - Acquire STM32L476RG development board (Nucleo-L476RG recommended)
   - Set up ST-Link debugger
   - Prepare test equipment (logic analyzer, oscilloscope)

### 8.2 Development Roadmap

**Week 1-2: Foundation**
- Integrate STM32 HAL library
- Create build system
- Implement GPIO driver
- Test with LED blink

**Week 3-4: Communication Drivers**
- Implement SPI driver
- Implement UART driver
- Implement I2C driver
- Test each driver independently

**Week 5-6: Remaining Drivers**
- Implement Flash driver
- Implement ADC driver
- Implement Watchdog driver
- Update FreeRTOS configuration

**Week 7-8: Integration**
- Update device drivers
- Test radio communication
- Test sensor reading
- Test OBDH/EPS interfaces

**Week 9-10: System Testing**
- Full system integration
- Uplink/downlink testing
- Stress testing
- Power consumption analysis

**Week 11-12: Validation & Documentation**
- Complete all unit tests
- Complete integration tests
- Update documentation
- Code review

### 8.3 Success Criteria

The port is complete when:

✅ All drivers compiled without errors

✅ All unit tests pass

✅ FreeRTOS tasks running correctly

✅ Radio TX/RX functional

✅ Sensor telemetry accurate

✅ OBDH/EPS communication working

✅ Watchdog preventing system hangs

✅ Flash persistence verified

✅ Power consumption meets requirements

✅ Full system runs for 24+ hours without failure

---

## 9. Resources

### 9.1 Documentation

**STM32L476RG:**
- [Datasheet DS10198](https://www.st.com/resource/en/datasheet/stm32l476rg.pdf)
- [Reference Manual RM0351](https://www.st.com/resource/en/reference_manual/rm0351-stm32l47xxx-stm32l48xxx-stm32l49xxx-and-stm32l4axxx-advanced-armbased-32bit-mcus-stmicroelectronics.pdf)
- [Programming Manual PM0214](https://www.st.com/resource/en/programming_manual/pm0214-stm32-cortexm4-mcus-and-mpus-programming-manual-stmicroelectronics.pdf)

**STM32 HAL:**
- [STM32CubeL4 Package](https://www.st.com/en/embedded-software/stm32cubel4.html)
- [HAL User Manual UM1884](https://www.st.com/resource/en/user_manual/um1884-description-of-stm32l4l4-hal-and-lowlayer-drivers-stmicroelectronics.pdf)

**FreeRTOS:**
- [FreeRTOS Documentation](https://www.freertos.org/Documentation/RTOS_book.html)
- [ARM Cortex-M4F Port](https://www.freertos.org/RTOS-Cortex-M3-M4.html)

**Tools:**
- [ARM GCC Toolchain](https://developer.arm.com/tools-and-software/open-source-software/developer-tools/gnu-toolchain/gnu-rm)
- [OpenOCD](http://openocd.org/)
- [STM32CubeIDE](https://www.st.com/en/development-tools/stm32cubeide.html)

### 9.2 Contact Information

For questions or assistance with the port:
- **GitHub Repository**: https://github.com/spacelab-ufsc/ttc2
- **Issues**: Create an issue on GitHub
- **Email**: [Project maintainer email]

---

## 10. Conclusion

This porting guide provides a comprehensive roadmap for migrating the TTC 2.0 firmware from MSP430F6659 to STM32L476RG. The low-level infrastructure and documentation are complete, providing a solid foundation for the remaining driver-level work.

**Estimated Total Effort:** 12-16 weeks (1 experienced developer)

**Key Success Factors:**
1. Systematic bottom-up approach
2. Thorough testing at each layer
3. Leveraging hardware abstraction
4. Complete documentation

With the foundation in place, the remaining work is well-defined and achievable. The port will result in a more capable, efficient, and maintainable firmware platform for the TTC 2.0 satellite communication system.

---

## Revision History

| Version | Date | Author | Description |
|---------|------|--------|-------------|
| 1.0 | 2024-11-18 | Port Team | Initial comprehensive porting guide |

---

**Document Status:** ✅ COMPLETE

**Last Updated:** 2024-11-18

**Next Review:** Upon completion of driver layer
