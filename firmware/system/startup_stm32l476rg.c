/**
 * \brief STM32L476RG Startup Code
 * \author TTC 2.0 Development Team
 * \version 2.0
 * \date 2025
 *
 * This file contains the startup code for STM32L476RG microcontroller.
 * It provides:
 * - Interrupt vector table
 * - Reset handler
 * - Default interrupt handlers
 * - System initialization
 *
 * Memory initialization sequence:
 * 1. Copy .data section from Flash to RAM
 * 2. Zero-initialize .bss section
 * 3. Call SystemInit() for clock/cache setup
 * 4. Call __libc_init_array() for C++ constructors
 * 5. Call main()
 */

#include <stdint.h>
#include <string.h>

/* ============================= */
/* == External Declarations   == */
/* ============================= */

/* Linker script symbols */
extern uint32_t _sidata;   /* Start address for .data in Flash */
extern uint32_t _sdata;    /* Start address for .data in RAM */
extern uint32_t _edata;    /* End address for .data in RAM */
extern uint32_t _sbss;     /* Start address for .bss */
extern uint32_t _ebss;     /* End address for .bss */
extern uint32_t _estack;   /* Initial stack pointer */

/* System initialization function */
extern void SystemInit(void);

/* Application entry point */
extern int main(void);

/* C++ constructors initialization (if using C++) */
extern void __libc_init_array(void);

/* ============================= */
/* == Function Prototypes     == */
/* ============================= */

void Reset_Handler(void);
void Default_Handler(void);

/* Cortex-M4 Core Exception Handlers */
void NMI_Handler(void)                  __attribute__((weak, alias("Default_Handler")));
void HardFault_Handler(void)            __attribute__((weak, alias("Default_Handler")));
void MemManage_Handler(void)            __attribute__((weak, alias("Default_Handler")));
void BusFault_Handler(void)             __attribute__((weak, alias("Default_Handler")));
void UsageFault_Handler(void)           __attribute__((weak, alias("Default_Handler")));
void SVC_Handler(void)                  __attribute__((weak, alias("Default_Handler")));
void DebugMon_Handler(void)             __attribute__((weak, alias("Default_Handler")));
void PendSV_Handler(void)               __attribute__((weak, alias("Default_Handler")));
void SysTick_Handler(void)              __attribute__((weak, alias("Default_Handler")));

/* STM32L476RG Peripheral Interrupt Handlers */
void WWDG_IRQHandler(void)              __attribute__((weak, alias("Default_Handler")));
void PVD_PVM_IRQHandler(void)           __attribute__((weak, alias("Default_Handler")));
void TAMP_STAMP_IRQHandler(void)        __attribute__((weak, alias("Default_Handler")));
void RTC_WKUP_IRQHandler(void)          __attribute__((weak, alias("Default_Handler")));
void FLASH_IRQHandler(void)             __attribute__((weak, alias("Default_Handler")));
void RCC_IRQHandler(void)               __attribute__((weak, alias("Default_Handler")));
void EXTI0_IRQHandler(void)             __attribute__((weak, alias("Default_Handler")));
void EXTI1_IRQHandler(void)             __attribute__((weak, alias("Default_Handler")));
void EXTI2_IRQHandler(void)             __attribute__((weak, alias("Default_Handler")));
void EXTI3_IRQHandler(void)             __attribute__((weak, alias("Default_Handler")));
void EXTI4_IRQHandler(void)             __attribute__((weak, alias("Default_Handler")));
void DMA1_Channel1_IRQHandler(void)     __attribute__((weak, alias("Default_Handler")));
void DMA1_Channel2_IRQHandler(void)     __attribute__((weak, alias("Default_Handler")));
void DMA1_Channel3_IRQHandler(void)     __attribute__((weak, alias("Default_Handler")));
void DMA1_Channel4_IRQHandler(void)     __attribute__((weak, alias("Default_Handler")));
void DMA1_Channel5_IRQHandler(void)     __attribute__((weak, alias("Default_Handler")));
void DMA1_Channel6_IRQHandler(void)     __attribute__((weak, alias("Default_Handler")));
void DMA1_Channel7_IRQHandler(void)     __attribute__((weak, alias("Default_Handler")));
void ADC1_2_IRQHandler(void)            __attribute__((weak, alias("Default_Handler")));
void CAN1_TX_IRQHandler(void)           __attribute__((weak, alias("Default_Handler")));
void CAN1_RX0_IRQHandler(void)          __attribute__((weak, alias("Default_Handler")));
void CAN1_RX1_IRQHandler(void)          __attribute__((weak, alias("Default_Handler")));
void CAN1_SCE_IRQHandler(void)          __attribute__((weak, alias("Default_Handler")));
void EXTI9_5_IRQHandler(void)           __attribute__((weak, alias("Default_Handler")));
void TIM1_BRK_TIM15_IRQHandler(void)    __attribute__((weak, alias("Default_Handler")));
void TIM1_UP_TIM16_IRQHandler(void)     __attribute__((weak, alias("Default_Handler")));
void TIM1_TRG_COM_TIM17_IRQHandler(void) __attribute__((weak, alias("Default_Handler")));
void TIM1_CC_IRQHandler(void)           __attribute__((weak, alias("Default_Handler")));
void TIM2_IRQHandler(void)              __attribute__((weak, alias("Default_Handler")));
void TIM3_IRQHandler(void)              __attribute__((weak, alias("Default_Handler")));
void TIM4_IRQHandler(void)              __attribute__((weak, alias("Default_Handler")));
void I2C1_EV_IRQHandler(void)           __attribute__((weak, alias("Default_Handler")));
void I2C1_ER_IRQHandler(void)           __attribute__((weak, alias("Default_Handler")));
void I2C2_EV_IRQHandler(void)           __attribute__((weak, alias("Default_Handler")));
void I2C2_ER_IRQHandler(void)           __attribute__((weak, alias("Default_Handler")));
void SPI1_IRQHandler(void)              __attribute__((weak, alias("Default_Handler")));
void SPI2_IRQHandler(void)              __attribute__((weak, alias("Default_Handler")));
void USART1_IRQHandler(void)            __attribute__((weak, alias("Default_Handler")));
void USART2_IRQHandler(void)            __attribute__((weak, alias("Default_Handler")));
void USART3_IRQHandler(void)            __attribute__((weak, alias("Default_Handler")));
void EXTI15_10_IRQHandler(void)         __attribute__((weak, alias("Default_Handler")));
void RTC_Alarm_IRQHandler(void)         __attribute__((weak, alias("Default_Handler")));
void DFSDM1_FLT3_IRQHandler(void)       __attribute__((weak, alias("Default_Handler")));
void TIM8_BRK_IRQHandler(void)          __attribute__((weak, alias("Default_Handler")));
void TIM8_UP_IRQHandler(void)           __attribute__((weak, alias("Default_Handler")));
void TIM8_TRG_COM_IRQHandler(void)      __attribute__((weak, alias("Default_Handler")));
void TIM8_CC_IRQHandler(void)           __attribute__((weak, alias("Default_Handler")));
void ADC3_IRQHandler(void)              __attribute__((weak, alias("Default_Handler")));
void FMC_IRQHandler(void)               __attribute__((weak, alias("Default_Handler")));
void SDMMC1_IRQHandler(void)            __attribute__((weak, alias("Default_Handler")));
void TIM5_IRQHandler(void)              __attribute__((weak, alias("Default_Handler")));
void SPI3_IRQHandler(void)              __attribute__((weak, alias("Default_Handler")));
void UART4_IRQHandler(void)             __attribute__((weak, alias("Default_Handler")));
void UART5_IRQHandler(void)             __attribute__((weak, alias("Default_Handler")));
void TIM6_DAC_IRQHandler(void)          __attribute__((weak, alias("Default_Handler")));
void TIM7_IRQHandler(void)              __attribute__((weak, alias("Default_Handler")));
void DMA2_Channel1_IRQHandler(void)     __attribute__((weak, alias("Default_Handler")));
void DMA2_Channel2_IRQHandler(void)     __attribute__((weak, alias("Default_Handler")));
void DMA2_Channel3_IRQHandler(void)     __attribute__((weak, alias("Default_Handler")));
void DMA2_Channel4_IRQHandler(void)     __attribute__((weak, alias("Default_Handler")));
void DMA2_Channel5_IRQHandler(void)     __attribute__((weak, alias("Default_Handler")));
void DFSDM1_FLT0_IRQHandler(void)       __attribute__((weak, alias("Default_Handler")));
void DFSDM1_FLT1_IRQHandler(void)       __attribute__((weak, alias("Default_Handler")));
void DFSDM1_FLT2_IRQHandler(void)       __attribute__((weak, alias("Default_Handler")));
void COMP_IRQHandler(void)              __attribute__((weak, alias("Default_Handler")));
void LPTIM1_IRQHandler(void)            __attribute__((weak, alias("Default_Handler")));
void LPTIM2_IRQHandler(void)            __attribute__((weak, alias("Default_Handler")));
void OTG_FS_IRQHandler(void)            __attribute__((weak, alias("Default_Handler")));
void DMA2_Channel6_IRQHandler(void)     __attribute__((weak, alias("Default_Handler")));
void DMA2_Channel7_IRQHandler(void)     __attribute__((weak, alias("Default_Handler")));
void LPUART1_IRQHandler(void)           __attribute__((weak, alias("Default_Handler")));
void QUADSPI_IRQHandler(void)           __attribute__((weak, alias("Default_Handler")));
void I2C3_EV_IRQHandler(void)           __attribute__((weak, alias("Default_Handler")));
void I2C3_ER_IRQHandler(void)           __attribute__((weak, alias("Default_Handler")));
void SAI1_IRQHandler(void)              __attribute__((weak, alias("Default_Handler")));
void SAI2_IRQHandler(void)              __attribute__((weak, alias("Default_Handler")));
void SWPMI1_IRQHandler(void)            __attribute__((weak, alias("Default_Handler")));
void TSC_IRQHandler(void)               __attribute__((weak, alias("Default_Handler")));
void LCD_IRQHandler(void)               __attribute__((weak, alias("Default_Handler")));
void RNG_IRQHandler(void)               __attribute__((weak, alias("Default_Handler")));
void FPU_IRQHandler(void)               __attribute__((weak, alias("Default_Handler")));

/* ============================= */
/* == Interrupt Vector Table  == */
/* ============================= */

/**
 * \brief Interrupt vector table for STM32L476RG
 *
 * This table is placed at address 0x08000000 (Flash start) by the linker.
 * The first entry is the initial stack pointer, followed by exception handlers.
 */
__attribute__((section(".isr_vector")))
const void *vector_table[] = {
    /* Cortex-M4 Core Exceptions */
    (void *)&_estack,              /* Initial Stack Pointer */
    Reset_Handler,                 /* Reset Handler */
    NMI_Handler,                   /* NMI Handler */
    HardFault_Handler,             /* Hard Fault Handler */
    MemManage_Handler,             /* MPU Fault Handler */
    BusFault_Handler,              /* Bus Fault Handler */
    UsageFault_Handler,            /* Usage Fault Handler */
    0,                             /* Reserved */
    0,                             /* Reserved */
    0,                             /* Reserved */
    0,                             /* Reserved */
    SVC_Handler,                   /* SVCall Handler */
    DebugMon_Handler,              /* Debug Monitor Handler */
    0,                             /* Reserved */
    PendSV_Handler,                /* PendSV Handler */
    SysTick_Handler,               /* SysTick Handler */

    /* STM32L476RG Peripheral Interrupts */
    WWDG_IRQHandler,               /* Window WatchDog */
    PVD_PVM_IRQHandler,            /* PVD/PVM through EXTI Line detection */
    TAMP_STAMP_IRQHandler,         /* Tamper and TimeStamps */
    RTC_WKUP_IRQHandler,           /* RTC Wakeup */
    FLASH_IRQHandler,              /* FLASH */
    RCC_IRQHandler,                /* RCC */
    EXTI0_IRQHandler,              /* EXTI Line0 */
    EXTI1_IRQHandler,              /* EXTI Line1 */
    EXTI2_IRQHandler,              /* EXTI Line2 */
    EXTI3_IRQHandler,              /* EXTI Line3 */
    EXTI4_IRQHandler,              /* EXTI Line4 */
    DMA1_Channel1_IRQHandler,      /* DMA1 Channel 1 */
    DMA1_Channel2_IRQHandler,      /* DMA1 Channel 2 */
    DMA1_Channel3_IRQHandler,      /* DMA1 Channel 3 */
    DMA1_Channel4_IRQHandler,      /* DMA1 Channel 4 */
    DMA1_Channel5_IRQHandler,      /* DMA1 Channel 5 */
    DMA1_Channel6_IRQHandler,      /* DMA1 Channel 6 */
    DMA1_Channel7_IRQHandler,      /* DMA1 Channel 7 */
    ADC1_2_IRQHandler,             /* ADC1, ADC2 */
    CAN1_TX_IRQHandler,            /* CAN1 TX */
    CAN1_RX0_IRQHandler,           /* CAN1 RX0 */
    CAN1_RX1_IRQHandler,           /* CAN1 RX1 */
    CAN1_SCE_IRQHandler,           /* CAN1 SCE */
    EXTI9_5_IRQHandler,            /* External Line[9:5]s */
    TIM1_BRK_TIM15_IRQHandler,     /* TIM1 Break and TIM15 */
    TIM1_UP_TIM16_IRQHandler,      /* TIM1 Update and TIM16 */
    TIM1_TRG_COM_TIM17_IRQHandler, /* TIM1 Trigger/Commutation and TIM17 */
    TIM1_CC_IRQHandler,            /* TIM1 Capture Compare */
    TIM2_IRQHandler,               /* TIM2 */
    TIM3_IRQHandler,               /* TIM3 */
    TIM4_IRQHandler,               /* TIM4 */
    I2C1_EV_IRQHandler,            /* I2C1 Event */
    I2C1_ER_IRQHandler,            /* I2C1 Error */
    I2C2_EV_IRQHandler,            /* I2C2 Event */
    I2C2_ER_IRQHandler,            /* I2C2 Error */
    SPI1_IRQHandler,               /* SPI1 */
    SPI2_IRQHandler,               /* SPI2 */
    USART1_IRQHandler,             /* USART1 */
    USART2_IRQHandler,             /* USART2 */
    USART3_IRQHandler,             /* USART3 */
    EXTI15_10_IRQHandler,          /* External Line[15:10]s */
    RTC_Alarm_IRQHandler,          /* RTC Alarm (A and B) */
    DFSDM1_FLT3_IRQHandler,        /* DFSDM1 Filter 3 */
    TIM8_BRK_IRQHandler,           /* TIM8 Break */
    TIM8_UP_IRQHandler,            /* TIM8 Update */
    TIM8_TRG_COM_IRQHandler,       /* TIM8 Trigger and Commutation */
    TIM8_CC_IRQHandler,            /* TIM8 Capture Compare */
    ADC3_IRQHandler,               /* ADC3 */
    FMC_IRQHandler,                /* FMC */
    SDMMC1_IRQHandler,             /* SDMMC1 */
    TIM5_IRQHandler,               /* TIM5 */
    SPI3_IRQHandler,               /* SPI3 */
    UART4_IRQHandler,              /* UART4 */
    UART5_IRQHandler,              /* UART5 */
    TIM6_DAC_IRQHandler,           /* TIM6 and DAC */
    TIM7_IRQHandler,               /* TIM7 */
    DMA2_Channel1_IRQHandler,      /* DMA2 Channel 1 */
    DMA2_Channel2_IRQHandler,      /* DMA2 Channel 2 */
    DMA2_Channel3_IRQHandler,      /* DMA2 Channel 3 */
    DMA2_Channel4_IRQHandler,      /* DMA2 Channel 4 */
    DMA2_Channel5_IRQHandler,      /* DMA2 Channel 5 */
    DFSDM1_FLT0_IRQHandler,        /* DFSDM1 Filter 0 */
    DFSDM1_FLT1_IRQHandler,        /* DFSDM1 Filter 1 */
    DFSDM1_FLT2_IRQHandler,        /* DFSDM1 Filter 2 */
    COMP_IRQHandler,               /* COMP1 and COMP2 */
    LPTIM1_IRQHandler,             /* LP TIM1 */
    LPTIM2_IRQHandler,             /* LP TIM2 */
    OTG_FS_IRQHandler,             /* USB OTG FS */
    DMA2_Channel6_IRQHandler,      /* DMA2 Channel 6 */
    DMA2_Channel7_IRQHandler,      /* DMA2 Channel 7 */
    LPUART1_IRQHandler,            /* LP UART1 */
    QUADSPI_IRQHandler,            /* QUADSPI */
    I2C3_EV_IRQHandler,            /* I2C3 Event */
    I2C3_ER_IRQHandler,            /* I2C3 Error */
    SAI1_IRQHandler,               /* Serial Audio Interface 1 */
    SAI2_IRQHandler,               /* Serial Audio Interface 2 */
    SWPMI1_IRQHandler,             /* SWPMI1 */
    TSC_IRQHandler,                /* Touch Sense Controller */
    LCD_IRQHandler,                /* LCD */
    RNG_IRQHandler,                /* RNG */
    FPU_IRQHandler                 /* FPU */
};

/* ============================= */
/* == Reset Handler           == */
/* ============================= */

/**
 * \brief Reset Handler - Entry point after reset
 *
 * This function performs the following:
 * 1. Copy .data section from Flash to RAM
 * 2. Zero-initialize .bss section
 * 3. Call SystemInit() to configure clocks and caches
 * 4. Call C++ constructors (if any)
 * 5. Call main()
 */
void Reset_Handler(void)
{
    uint32_t *src, *dst;

    /* Copy .data section from Flash to RAM */
    src = &_sidata;
    dst = &_sdata;
    while (dst < &_edata)
    {
        *dst++ = *src++;
    }

    /* Zero-initialize .bss section */
    dst = &_sbss;
    while (dst < &_ebss)
    {
        *dst++ = 0;
    }

    /* Call system initialization (clocks, caches, etc.) */
    SystemInit();

    /* Call C++ constructors (does nothing if not using C++) */
    __libc_init_array();

    /* Call application entry point */
    main();

    /* If main() returns, loop forever */
    while (1)
    {
        __asm volatile ("nop");
    }
}

/* ============================= */
/* == Default Handler         == */
/* ============================= */

/**
 * \brief Default interrupt handler
 *
 * This handler is called for all unimplemented interrupts.
 * It enters an infinite loop to facilitate debugging.
 */
void Default_Handler(void)
{
    /* Infinite loop - indicates unhandled interrupt */
    while (1)
    {
        __asm volatile ("nop");
    }
}
