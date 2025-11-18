/**
 * \brief FreeRTOS Configuration for STM32L476RG
 * \author TTC 2.0 Development Team
 * \version 2.0
 * \date 2025
 *
 * FreeRTOS Kernel V10.2.1+ configuration for ARM Cortex-M4F (STM32L476RG)
 * This configuration is optimized for satellite communication tasks with
 * real-time constraints.
 */

#ifndef FREERTOS_CONFIG_H
#define FREERTOS_CONFIG_H

/*-----------------------------------------------------------
 * Application specific definitions for STM32L476RG
 *
 * See http://www.freertos.org/a00110.html for configuration details
 *----------------------------------------------------------*/

/* ########################## Kernel Configuration ######################## */

/**
 * \brief Preemptive scheduling
 * Tasks with higher priority will preempt lower priority tasks
 */
#define configUSE_PREEMPTION                    1

/**
 * \brief Idle and tick hooks
 * Idle hook: Called during idle task (for low-power modes)
 * Tick hook: Called during each tick interrupt (for timing)
 */
#define configUSE_IDLE_HOOK                     1
#define configUSE_TICK_HOOK                     0
#define configUSE_DAEMON_TASK_STARTUP_HOOK      0

/**
 * \brief CPU and tick configuration
 * CPU: 80 MHz (STM32L476RG max frequency)
 * Tick: 1000 Hz (1 ms tick period for precise timing)
 */
#define configCPU_CLOCK_HZ                      ( ( unsigned long ) 80000000 )
#define configTICK_RATE_HZ                      ( ( TickType_t ) 1000 )
#define configSYSTICK_CLOCK_HZ                  configCPU_CLOCK_HZ

/**
 * \brief Task configuration
 * Max priorities: 6 (0 = lowest, 5 = highest)
 * - Priority 0: Idle task
 * - Priority 1: Background tasks (heartbeat, watchdog)
 * - Priority 2: Periodic tasks (sensors, antenna)
 * - Priority 3: Communication tasks (uplink, downlink, servers)
 * - Priority 4: Critical tasks (radio reset)
 * - Priority 5: High priority tasks (startup, antenna deployment)
 */
#define configMAX_PRIORITIES                    ( 6 )
#define configMINIMAL_STACK_SIZE                ( ( uint16_t ) 128 )
#define configMAX_TASK_NAME_LEN                 ( 20 )

/**
 * \brief Memory configuration
 * Total heap: 40 KB (out of 128 KB SRAM)
 * Remaining SRAM used for stacks and globals
 */
#define configTOTAL_HEAP_SIZE                   ( ( size_t ) ( 40 * 1024 ) )
#define configSTACK_DEPTH_TYPE                  uint16_t

/**
 * \brief Tick type
 * 32-bit tick counter (not 16-bit) for longer operation without overflow
 * Overflow time: 2^32 ms / (1000 * 60 * 60 * 24) ≈ 49.7 days
 */
#define configUSE_16_BIT_TICKS                  0

/**
 * \brief Idle task yield
 * Allow other priority 0 tasks to run
 */
#define configIDLE_SHOULD_YIELD                 1

/* ########################## Synchronization Features #################### */

/**
 * \brief Mutexes and semaphores
 * Essential for protecting shared resources (radio, I2C, SPI)
 */
#define configUSE_MUTEXES                       1
#define configUSE_RECURSIVE_MUTEXES             1
#define configUSE_COUNTING_SEMAPHORES           1

/**
 * \brief Task notifications
 * Lightweight alternative to semaphores
 */
#define configUSE_TASK_NOTIFICATIONS            1
#define configTASK_NOTIFICATION_ARRAY_ENTRIES   3

/* ########################## Software Timers ############################# */

/**
 * \brief Software timer configuration
 * Used for periodic operations and timeouts
 */
#define configUSE_TIMERS                        1
#define configTIMER_TASK_PRIORITY               ( 3 )
#define configTIMER_QUEUE_LENGTH                10
#define configTIMER_TASK_STACK_DEPTH            ( configMINIMAL_STACK_SIZE * 2 )

/* ########################## Debug and Monitoring ######################## */

/**
 * \brief Stack overflow checking
 * Level 2: Check stack during context switch (higher overhead but safer)
 */
#define configCHECK_FOR_STACK_OVERFLOW          2

/**
 * \brief Malloc failed hook
 * Called when heap allocation fails
 */
#define configUSE_MALLOC_FAILED_HOOK            1

/**
 * \brief Trace facility
 * Enable for debugging task states
 */
#define configUSE_TRACE_FACILITY                1
#define configUSE_STATS_FORMATTING_FUNCTIONS    1

/**
 * \brief Queue registry
 * For debugging queue usage (set > 0 to enable)
 */
#define configQUEUE_REGISTRY_SIZE               0

/**
 * \brief Runtime statistics
 * Track CPU usage per task (requires timer for high-resolution timing)
 */
#define configGENERATE_RUN_TIME_STATS           0
#define configUSE_APPLICATION_TASK_TAG          0

/* ########################## Co-routines ################################# */

/**
 * \brief Co-routines (deprecated)
 * Not used in modern FreeRTOS applications
 */
#define configUSE_CO_ROUTINES                   0
#define configMAX_CO_ROUTINE_PRIORITIES         ( 2 )

/* ########################## ARM Cortex-M4 Specific ###################### */

/**
 * \brief Interrupt priorities
 * ARM Cortex-M4 has 4-bit priority (0-15)
 * STM32L4 implements 4 bits: 16 priority levels (0 = highest, 15 = lowest)
 *
 * Priority grouping: 4 bits for preemption, 0 bits for sub-priority
 *
 * Priorities 0-4: Never call FreeRTOS API functions (highest urgency)
 * Priority 5: SysTick (kernel tick) - configKERNEL_INTERRUPT_PRIORITY
 * Priorities 6-14: Can call FreeRTOS FromISR() functions
 * Priority 15: Lowest priority
 */

/**
 * \brief Kernel interrupt priority
 * SysTick and PendSV run at this priority (lowest)
 */
#define configKERNEL_INTERRUPT_PRIORITY         ( 15 << 4 )  /* Priority 15 */

/**
 * \brief Maximum syscall interrupt priority
 * Interrupts at or below this priority can call FreeRTOS API functions
 * Priority 5 = 0101b, shifted left by 4 = 0x50
 * Interrupts 0-4: Cannot call FreeRTOS APIs
 * Interrupts 5-15: Can call FreeRTOS FromISR() APIs
 */
#define configMAX_SYSCALL_INTERRUPT_PRIORITY    ( 5 << 4 )   /* Priority 5 */

/**
 * \brief Priority bits implemented
 * STM32L4 implements 4 priority bits
 */
#ifdef __NVIC_PRIO_BITS
    #define configPRIO_BITS                     __NVIC_PRIO_BITS
#else
    #define configPRIO_BITS                     4
#endif

/**
 * \brief Lowest interrupt priority
 * Used for SysTick and PendSV
 */
#define configLIBRARY_LOWEST_INTERRUPT_PRIORITY ( 15 )

/**
 * \brief Maximum syscall priority (numeric value)
 */
#define configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY ( 5 )

/* ########################## FreeRTOS API Includes ####################### */

/**
 * \brief API function inclusion
 * Include only required functions to reduce code size
 */
#define INCLUDE_vTaskPrioritySet                1
#define INCLUDE_uxTaskPriorityGet               1
#define INCLUDE_vTaskDelete                     1
#define INCLUDE_vTaskCleanUpResources           0
#define INCLUDE_vTaskSuspend                    1
#define INCLUDE_vTaskDelayUntil                 1
#define INCLUDE_vTaskDelay                      1
#define INCLUDE_xTaskGetSchedulerState          1
#define INCLUDE_xTimerPendFunctionCall          1
#define INCLUDE_xTaskGetCurrentTaskHandle       1
#define INCLUDE_uxTaskGetStackHighWaterMark     1
#define INCLUDE_xTaskGetIdleTaskHandle          1
#define INCLUDE_eTaskGetState                   1

/* ########################## Assertion ################################### */

/**
 * \brief Assertion macro
 * Disable interrupts and halt on assertion failure (for debugging)
 */
extern void vAssertCalled( const char * const pcFileName, unsigned long ulLine );
#define configASSERT( x ) \
    if( ( x ) == 0 ) { taskDISABLE_INTERRUPTS(); vAssertCalled( __FILE__, __LINE__ ); }

/* ########################## Memory Allocation ########################### */

/**
 * \brief Memory allocation scheme
 * heap_4.c: Best for dynamic allocation/deallocation with fragmentation handling
 *
 * Alternatives:
 * - heap_1.c: Simplest, no deallocation
 * - heap_2.c: Allows deallocation, no coalescence
 * - heap_3.c: Wraps malloc/free (not recommended for embedded)
 * - heap_4.c: Coalescent, best for general use (RECOMMENDED)
 * - heap_5.c: Like heap_4 but supports non-contiguous memory
 */
#define configSUPPORT_DYNAMIC_ALLOCATION        1
#define configSUPPORT_STATIC_ALLOCATION         0

/* ########################## Interrupt Handlers ########################## */

/**
 * \brief Map FreeRTOS interrupt handlers to ARM Cortex-M4 vectors
 * These are defined in the FreeRTOS port for ARM Cortex-M
 */
#define vPortSVCHandler                         SVC_Handler
#define xPortPendSVHandler                      PendSV_Handler
#define xPortSysTickHandler                     SysTick_Handler

/* ########################## Optional Features ########################### */

/**
 * \brief Event groups
 * Used for task synchronization (e.g., startup event)
 */
#define configUSE_EVENT_GROUPS                  1

/**
 * \brief Stream buffers
 * For inter-task data streaming
 */
#define configUSE_STREAM_BUFFERS                0

/**
 * \brief Message buffers
 * Built on stream buffers
 */
#define configUSE_MESSAGE_BUFFERS               0

/* ########################## Low Power Support ########################### */

/**
 * \brief Tickless idle mode
 * Enter low-power mode during idle (for power-constrained satellite operations)
 * Set to 1 to enable tickless idle (requires custom implementation)
 */
#define configUSE_TICKLESS_IDLE                 0

#if ( configUSE_TICKLESS_IDLE == 1 )
    /**
     * \brief Expected idle time before entering low-power mode
     * In tick periods (ms)
     */
    #define configEXPECTED_IDLE_TIME_BEFORE_SLEEP   2
#endif

/* ########################## Platform Configuration ###################### */

/**
 * \brief Total MPU regions
 * STM32L4 has MPU with 8 regions (if MPU is used)
 */
#define configTOTAL_MPU_REGIONS                 8

/**
 * \brief Use newlib reentrant structures
 * Enable if using newlib (recommended for thread-safe standard library)
 */
#define configUSE_NEWLIB_REENTRANT              0

/**
 * \brief Command line interface
 * FreeRTOS+CLI support (if needed)
 */
#define configCOMMAND_INT_MAX_OUTPUT_SIZE       256

#endif /* FREERTOS_CONFIG_H */
