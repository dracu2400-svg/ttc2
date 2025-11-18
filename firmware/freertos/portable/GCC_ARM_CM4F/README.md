# FreeRTOS ARM Cortex-M4F Port for STM32L476RG

This directory contains the FreeRTOS portable layer for ARM Cortex-M4F with hardware floating point (STM32L476RG).

## Overview

The ARM Cortex-M4F port provides:
- **Preemptive multitasking** with priority-based scheduling
- **Hardware FPU support** for efficient floating-point operations
- **Efficient context switching** using PendSV and SVC exceptions
- **Low interrupt latency** with BASEPRI register for critical sections
- **Low-power tickless idle** support (optional)

## Required Files

Copy these files from FreeRTOS distribution to this directory:

```
firmware/freertos/portable/GCC_ARM_CM4F/
├── port.c            # ARM Cortex-M4F port implementation
├── portmacro.h       # Port-specific macros and definitions
└── README.md         # This file
```

### Source Location

Get the files from FreeRTOS official distribution:
```
FreeRTOS/Source/portable/GCC/ARM_CM4F/
├── port.c
└── portmacro.h
```

Download from: https://www.freertos.org/a00104.html

## Port Features

### 1. Context Switching

The ARM Cortex-M4F port uses:
- **PendSV** exception for context switches
- **SVC** exception for starting the scheduler
- **SysTick** timer for the kernel tick (1 ms)

### 2. Interrupt Priority Management

The STM32L476RG implements **4 priority bits** (16 priority levels):

| Priority | Usage | FreeRTOS API Calls Allowed? |
|----------|-------|----------------------------|
| 0-4 | Critical interrupts | ❌ No - too high priority |
| 5 | configMAX_SYSCALL_INTERRUPT_PRIORITY | ✅ Yes - FromISR() functions |
| 6-14 | Standard interrupts | ✅ Yes - FromISR() functions |
| 15 | Kernel (SysTick, PendSV) | ✅ Yes - kernel only |

**Important**: Interrupts with priority 0-4 cannot call FreeRTOS API functions!

### 3. Critical Sections

The port implements critical sections using **BASEPRI** register:
- **Faster** than disabling all interrupts
- **Safer** - allows high-priority interrupts to run
- **Compatible** with nested critical sections

```c
taskENTER_CRITICAL();
// Protected code - interrupts ≥ priority 5 are disabled
taskEXIT_CRITICAL();
```

### 4. FPU Context Saving

The Cortex-M4F has hardware FPU with 32 single-precision registers (S0-S31).

**Lazy stacking** is used:
- FPU registers saved only if task uses FPU
- Reduces context switch overhead for non-FP tasks
- Automatically detected by hardware

To ensure FPU context is saved, the port sets `FPCCR` register:
```c
FPU->FPCCR |= (1 << 30) | (1 << 31);  // ASPEN and LSPEN bits
```

## Memory Requirements

| Item | Size | Notes |
|------|------|-------|
| Minimal task stack | 128 bytes | Without FPU usage |
| FPU overhead | +128 bytes | If task uses floating point |
| Context switch time | ~10-20 µs | @ 80 MHz |
| Interrupt latency | ~1-2 µs | Zero-latency for priority 0-4 |

## Integration Steps

### 1. Copy Port Files

```bash
# From FreeRTOS distribution
cp FreeRTOS/Source/portable/GCC/ARM_CM4F/port.c \
   firmware/freertos/portable/GCC_ARM_CM4F/

cp FreeRTOS/Source/portable/GCC/ARM_CM4F/portmacro.h \
   firmware/freertos/portable/GCC_ARM_CM4F/
```

### 2. Update Makefile

Add to compilation:
```makefile
# FreeRTOS portable layer
FREERTOS_PORT = firmware/freertos/portable/GCC_ARM_CM4F
FREERTOS_MEM  = firmware/freertos/portable/MemMang

SOURCES += $(FREERTOS_PORT)/port.c
SOURCES += $(FREERTOS_MEM)/heap_4.c

INCLUDES += -I $(FREERTOS_PORT)
```

### 3. Configure FreeRTOSConfig.h

Use the provided `firmware/config/FreeRTOSConfig_STM32L4.h`:
```bash
cp firmware/config/FreeRTOSConfig_STM32L4.h \
   firmware/config/FreeRTOSConfig.h
```

### 4. Setup Interrupt Vectors

Map FreeRTOS handlers in your startup file or interrupt vector table:

```c
void SVC_Handler(void)      __attribute__((weak, alias("vPortSVCHandler")));
void PendSV_Handler(void)   __attribute__((weak, alias("xPortPendSVHandler")));
void SysTick_Handler(void)  __attribute__((weak, alias("xPortSysTickHandler")));
```

Or in `stm32l4xx_it.c`:
```c
void SVC_Handler(void)
{
    vPortSVCHandler();
}

void PendSV_Handler(void)
{
    xPortPendSVHandler();
}

void SysTick_Handler(void)
{
    if (xTaskGetSchedulerState() != taskSCHEDULER_NOT_STARTED)
    {
        xPortSysTickHandler();
    }
    HAL_IncTick();  // For HAL timebase
}
```

### 5. Start the Scheduler

In `main.c`:
```c
#include "FreeRTOS.h"
#include "task.h"

int main(void)
{
    /* Initialize hardware */
    SystemInit();
    system_clock_config();

    /* Create tasks */
    xTaskCreate(task_startup, "Startup", 500, NULL, 5, NULL);
    // ... more tasks

    /* Start scheduler - never returns */
    vTaskStartScheduler();

    /* Should never reach here */
    for(;;);
}
```

## Compiler Flags

Required GCC flags for ARM Cortex-M4F with FPU:

```makefile
# CPU and FPU
CFLAGS += -mcpu=cortex-m4
CFLAGS += -mthumb
CFLAGS += -mfpu=fpv4-sp-d16        # Single-precision FPU
CFLAGS += -mfloat-abi=hard         # Use FPU for all floating point

# Optimization
CFLAGS += -O2                       # Or -Os for size
CFLAGS += -ffunction-sections
CFLAGS += -fdata-sections

# Linker flags
LDFLAGS += -Wl,--gc-sections        # Remove unused sections
LDFLAGS += --specs=nano.specs       # Use newlib-nano
LDFLAGS += -lc -lm -lnosys          # Standard libraries
```

## Stack Size Guidelines

Recommended stack sizes for TTC 2.0 tasks:

| Task Type | Stack Size | Reason |
|-----------|------------|--------|
| Startup | 500 bytes | Initialization, temporary buffers |
| Communication (UART/SPI) | 2000 bytes | Protocol buffers |
| Radio tasks | 2000 bytes | Packet processing |
| Server tasks | 1000-2000 bytes | Command processing |
| Periodic tasks | 128-256 bytes | Simple operations |
| Background tasks | 128-160 bytes | LED toggle, watchdog kick |

**Formula**: `Stack Size = Local Variables + Call Chain + ISR Nesting + Margin (20%)`

## Debugging

### 1. Stack Overflow Detection

FreeRTOS provides stack checking:
```c
configCHECK_FOR_STACK_OVERFLOW = 2  // Enable in FreeRTOSConfig.h

void vApplicationStackOverflowHook(TaskHandle_t xTask, char *pcTaskName)
{
    // Called when stack overflow detected
    printf("Stack overflow in task: %s\n", pcTaskName);
    for(;;);  // Halt
}
```

### 2. Check Stack Usage

```c
UBaseType_t uxHighWaterMark = uxTaskGetStackHighWaterMark(NULL);
printf("Stack free: %u bytes\n", uxHighWaterMark * sizeof(StackType_t));
```

### 3. List All Tasks

```c
#if ( configUSE_TRACE_FACILITY == 1 )
char buffer[512];
vTaskList(buffer);
printf("Task List:\n%s\n", buffer);
#endif
```

### 4. Hard Fault Debugging

If hard fault occurs during context switch, check:
1. **Stack alignment**: ARM requires 8-byte aligned stack
2. **Stack size**: Ensure task stacks are large enough
3. **FPU settings**: Verify FPCCR configuration
4. **Priority levels**: Check interrupt priorities are correct

## Performance

At 80 MHz STM32L476RG:
- **Context switch**: ~10-20 µs (400-800 cycles)
- **Tick interrupt**: ~5 µs (200 cycles)
- **ISR latency**: 12 cycles (tail-chaining), 21 cycles (cold start)
- **Queue send/receive**: ~2-3 µs

## References

- [FreeRTOS Cortex-M4F Port](https://www.freertos.org/RTOS-Cortex-M3-M4.html)
- [ARM Cortex-M4 Technical Reference](https://developer.arm.com/documentation/100166/0001/)
- [STM32L476RG Reference Manual RM0351](https://www.st.com/resource/en/reference_manual/rm0351-stm32l47xxx-stm32l48xxx-stm32l49xxx-and-stm32l4axxx-advanced-armbased-32bit-mcus-stmicroelectronics.pdf)
- [FreeRTOS Documentation](https://www.freertos.org/Documentation/RTOS_book.html)

## License

FreeRTOS kernel is distributed under MIT license.
See: https://www.freertos.org/a00114.html
