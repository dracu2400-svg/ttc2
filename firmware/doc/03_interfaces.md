# TTC 2.0 Firmware Interfaces Documentation

## Document Information

- **Version**: 2.0 (STM32L476RG Port)
- **Date**: 2025
- **Author**: TTC 2.0 Development Team

---

## Table of Contents

1. [Overview](#overview)
2. [Radio Interface (SPI/GPIO)](#radio-interface-spigpio)
3. [OBDH Interface (UART)](#obdh-interface-uart)
4. [EPS Interface (I2C/UART)](#eps-interface-i2cuart)
5. [Antenna Interface (I2C)](#antenna-interface-i2c)
6. [Debug Interface (UART)](#debug-interface-uart)
7. [Power Monitor Interface (I2C)](#power-monitor-interface-i2c)
8. [Temperature Sensor Interface](#temperature-sensor-interface)

---

## 1. Overview

### 1.1 Interface Summary

| Interface | Protocol | Pins | Speed | Purpose |
|-----------|----------|------|-------|---------|
| Radio (Si446x) | SPI1 | PA5-7, PB6 | 1 MHz | RF transceiver control |
| OBDH | USART2 | PA2-3 | 115200 | On-board computer |
| EPS | I2C1 or USART3 | PB8-9 | 100 kHz | Power system |
| Antenna | I2C2 | PB10-11 | 100 kHz | Antenna deployment |
| Debug | USART1 | PA9-10 | 115200 | Debug console |
| Power Monitor | I2C1 | PB8-9 | 100 kHz | INA22x sensor |
| Temp Sensor | ADC1 | PC0 | - | Temperature reading |

---

## 2. Radio Interface (SPI/GPIO)

### 2.1 Hardware Configuration

**Primary Radio: Si446x**

| Signal | STM32 Pin | GPIO_PIN | Direction | Function |
|--------|-----------|----------|-----------|----------|
| SCK | PA5 | GPIO_PIN_5 | Output | SPI clock |
| MISO | PA6 | GPIO_PIN_6 | Input | SPI data in |
| MOSI | PA7 | GPIO_PIN_7 | Output | SPI data out |
| NSS/CS | PB6 | GPIO_PIN_22 | Output | Chip select (active low) |
| NIRQ | PB5 | GPIO_PIN_21 | Input | Interrupt (active low) |
| SDN | PB4 | GPIO_PIN_20 | Output | Shutdown (active high) |

### 2.2 SPI Configuration

```c
/* SPI1 Configuration for Si446x */
SPI_HandleTypeDef hspi1 = {
    .Instance = SPI1,
    .Init = {
        .Mode = SPI_MODE_MASTER,
        .Direction = SPI_DIRECTION_2LINES,
        .DataSize = SPI_DATASIZE_8BIT,
        .CLKPolarity = SPI_POLARITY_LOW,    /* CPOL = 0 */
        .CLKPhase = SPI_PHASE_1EDGE,        /* CPHA = 0 */
        .NSS = SPI_NSS_SOFT,
        .BaudRatePrescaler = SPI_BAUDRATEPRESCALER_16,  /* 80MHz/16 = 5MHz */
        .FirstBit = SPI_FIRSTBIT_MSB,
        .TIMode = SPI_TIMODE_DISABLE,
        .CRCCalculation = SPI_CRCCALCULATION_DISABLE
    }
};
```

**SPI Speed**: 5 MHz (within Si446x max 10 MHz)

### 2.3 Communication Protocol

**Command Structure**:
```
┌─────┬─────┬────────────┬─────────────┐
│ CMD │ LEN │ Parameters │  Response   │
└─────┴─────┴────────────┴─────────────┘
```

**Example: Read GPIO pins**
```c
/* Send command */
uint8_t cmd[] = {0x20, 0x00, 0x00, 0x00};  /* CMD=0x20 (GPIO_PIN_CFG) */
gpio_set_state(SPI1_CS, 0);                /* CS low */
spi_write(SPI1, cmd, 4);
spi_read(SPI1, response, 1);               /* Read CTS */
gpio_set_state(SPI1_CS, 1);                /* CS high */
```

### 2.4 Interrupt Handling

**NIRQ Signal**:
- **Active low** when interrupt pending
- Configure EXTI on falling edge
- Read interrupt status via SPI command

```c
/* EXTI configuration */
void radio_nirq_init(void) {
    GPIO_InitTypeDef GPIO_InitStruct = {
        .Pin = GPIO_PIN_5,              /* PB5 */
        .Mode = GPIO_MODE_IT_FALLING,   /* Falling edge */
        .Pull = GPIO_PULLUP
    };
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

    HAL_NVIC_SetPriority(EXTI9_5_IRQn, 6, 0);
    HAL_NVIC_EnableIRQ(EXTI9_5_IRQn);
}

/* ISR */
void EXTI9_5_IRQHandler(void) {
    if (__HAL_GPIO_EXTI_GET_IT(GPIO_PIN_5)) {
        __HAL_GPIO_EXTI_CLEAR_IT(GPIO_PIN_5);
        xSemaphoreGiveFromISR(radio_irq_sem, NULL);
    }
}
```

---

## 3. OBDH Interface (UART)

### 3.1 Hardware Configuration

**USART2**

| Signal | STM32 Pin | GPIO_PIN | Function |
|--------|-----------|----------|----------|
| TX | PA2 | GPIO_PIN_2 | USART2_TX |
| RX | PA3 | GPIO_PIN_3 | USART2_RX |

### 3.2 UART Configuration

```c
/* USART2 Configuration */
UART_HandleTypeDef huart2 = {
    .Instance = USART2,
    .Init = {
        .BaudRate = 115200,
        .WordLength = UART_WORDLENGTH_8B,
        .StopBits = UART_STOPBITS_1,
        .Parity = UART_PARITY_NONE,
        .Mode = UART_MODE_TX_RX,
        .HwFlowCtl = UART_HWCONTROL_NONE,
        .OverSampling = UART_OVERSAMPLING_16
    }
};
```

### 3.3 Protocol Specification

**Frame Format**:
```
┌──────┬────────┬─────────┬─────────┬─────┐
│ SOF  │ Length │ Command │ Payload │ CRC │
│ 0x7E │ 1 byte │ 1 byte  │ N bytes │ 2 B │
└──────┴────────┴─────────┴─────────┴─────┘
```

**Field Descriptions**:
- **SOF**: Start of Frame (0x7E)
- **Length**: Total packet length excluding SOF and CRC
- **Command**: Command identifier
- **Payload**: Command-specific data
- **CRC**: CRC-16/CCITT over Length, Command, and Payload

**Example Commands**:

| Command | ID | Direction | Description |
|---------|-----|-----------|-------------|
| REQUEST_TIME | 0x01 | OBDH → TTC | Request current satellite time |
| SET_TIME | 0x02 | OBDH → TTC | Set satellite time |
| REQUEST_TELEMETRY | 0x10 | OBDH → TTC | Request TTC telemetry |
| FORWARD_COMMAND | 0x20 | TTC → OBDH | Forward ground command |
| TELEMETRY_DATA | 0x30 | TTC → OBDH | Send telemetry data |

### 3.4 Example Transaction

**OBDH requests time**:
```
TX (OBDH): 7E 02 01 XX XX
           │  │  │  └─┴─ CRC
           │  │  └─ Command: REQUEST_TIME
           │  └─ Length: 2
           └─ SOF

RX (TTC):  7E 06 81 12 34 56 78 XX XX
           │  │  │  └──┴──┴──┴─ Timestamp (4 bytes)
           │  │  └─ Response: TIME_DATA
           │  └─ Length: 6
           └─ SOF
```

---

## 4. EPS Interface (I2C/UART)

### 4.1 Hardware Configuration

**Option 1: I2C1** (Preferred)

| Signal | STM32 Pin | GPIO_PIN | Function |
|--------|-----------|----------|----------|
| SCL | PB8 | GPIO_PIN_24 | I2C1_SCL |
| SDA | PB9 | GPIO_PIN_25 | I2C1_SDA |

**Option 2: USART3** (Backup)

| Signal | STM32 Pin | GPIO_PIN | Function |
|--------|-----------|----------|----------|
| TX | PB10 | GPIO_PIN_26 | USART3_TX |
| RX | PB11 | GPIO_PIN_27 | USART3_RX |

### 4.2 I2C Configuration

```c
/* I2C1 Configuration */
I2C_HandleTypeDef hi2c1 = {
    .Instance = I2C1,
    .Init = {
        .Timing = 0x10909CEC,       /* 100 kHz @ 80 MHz */
        .OwnAddress1 = 0x00,        /* Not used (master) */
        .AddressingMode = I2C_ADDRESSINGMODE_7BIT,
        .DualAddressMode = I2C_DUALADDRESS_DISABLE,
        .GeneralCallMode = I2C_GENERALCALL_DISABLE,
        .NoStretchMode = I2C_NOSTRETCH_DISABLE
    }
};
```

### 4.3 I2C Register Map

**EPS Slave Address**: 0x2B (7-bit)

| Register | Offset | Size | Access | Description |
|----------|--------|------|--------|-------------|
| VOLTAGE | 0x00 | 2 | R | Battery voltage (mV) |
| CURRENT | 0x02 | 2 | R | System current (mA) |
| POWER | 0x04 | 2 | R | Power consumption (mW) |
| BATTERY_SOC | 0x06 | 1 | R | State of charge (%) |
| TEMPERATURE | 0x07 | 2 | R | Temperature (°C × 10) |
| OUTPUT_EN | 0x10 | 1 | R/W | Enable outputs (bit mask) |
| RESET | 0x20 | 1 | W | Reset EPS (write 0xAA) |

### 4.4 Example I2C Transaction

**Read battery voltage**:
```c
uint16_t voltage;
uint8_t reg_addr = 0x00;  /* VOLTAGE register */

/* Write register address */
HAL_I2C_Master_Transmit(&hi2c1, EPS_ADDR << 1, &reg_addr, 1, 100);

/* Read 2 bytes */
HAL_I2C_Master_Receive(&hi2c1, EPS_ADDR << 1, (uint8_t*)&voltage, 2, 100);

printf("Battery: %u mV\n", voltage);
```

---

## 5. Antenna Interface (I2C)

### 5.1 Hardware Configuration

**I2C2**

| Signal | STM32 Pin | GPIO_PIN | Function |
|--------|-----------|----------|----------|
| SCL | PB10 | GPIO_PIN_26 | I2C2_SCL |
| SDA | PB11 | GPIO_PIN_27 | I2C2_SDA |

### 5.2 ISIS Antenna System

**Slave Address**: 0x31 (7-bit)

**Deployment Sequence**:
1. Wait 30 minutes after launch
2. Deploy antennas sequentially (1, 2, 3, 4)
3. Each deployment: 5 seconds pulse
4. Verify deployment status
5. Retry up to 3 times if failed

### 5.3 Command Set

| Command | Code | Parameters | Description |
|---------|------|------------|-------------|
| ARM | 0xAD | None | Arm deployment system |
| DISARM | 0xAC | None | Disarm deployment system |
| DEPLOY_1 | 0xA1 | Timeout (1 byte) | Deploy antenna 1 |
| DEPLOY_2 | 0xA2 | Timeout (1 byte) | Deploy antenna 2 |
| DEPLOY_3 | 0xA3 | Timeout (1 byte) | Deploy antenna 3 |
| DEPLOY_4 | 0xA4 | Timeout (1 byte) | Deploy antenna 4 |
| GET_STATUS | 0xC3 | None | Read deployment status |
| GET_TEMP | 0xC0 | None | Read temperature |

### 5.4 Status Register

```
Bit 7   6   5   4   3   2   1   0
    │   │   │   │   │   │   │   └─ Antenna 1 Deployed
    │   │   │   │   │   │   └───── Antenna 2 Deployed
    │   │   │   │   │   └───────── Antenna 3 Deployed
    │   │   │   │   └───────────── Antenna 4 Deployed
    │   │   │   └───────────────── Antenna 1 Timeout
    │   │   └───────────────────── Antenna 2 Timeout
    │   └───────────────────────── Antenna 3 Timeout
    └───────────────────────────── Antenna 4 Timeout
```

### 5.5 Example Deployment

```c
/* Deploy antenna 1 with 5 second timeout */
uint8_t cmd[] = {0xA1, 0x05};
HAL_I2C_Master_Transmit(&hi2c2, ANTENNA_ADDR << 1, cmd, 2, 1000);

/* Wait for deployment */
HAL_Delay(5500);

/* Read status */
cmd[0] = 0xC3;
HAL_I2C_Master_Transmit(&hi2c2, ANTENNA_ADDR << 1, cmd, 1, 1000);
uint8_t status;
HAL_I2C_Master_Receive(&hi2c2, ANTENNA_ADDR << 1, &status, 1, 1000);

if (status & 0x01) {
    printf("Antenna 1 deployed successfully\n");
} else {
    printf("Antenna 1 deployment failed\n");
}
```

---

## 6. Debug Interface (UART)

### 6.1 Hardware Configuration

**USART1**

| Signal | STM32 Pin | GPIO_PIN | Function |
|--------|-----------|----------|----------|
| TX | PA9 | GPIO_PIN_9 | USART1_TX |
| RX | PA10 | GPIO_PIN_10 | USART1_RX |

### 6.2 UART Configuration

```c
/* USART1 Configuration */
UART_HandleTypeDef huart1 = {
    .Instance = USART1,
    .Init = {
        .BaudRate = 115200,
        .WordLength = UART_WORDLENGTH_8B,
        .StopBits = UART_STOPBITS_1,
        .Parity = UART_PARITY_NONE,
        .Mode = UART_MODE_TX_RX,
        .HwFlowCtl = UART_HWCONTROL_NONE
    }
};
```

### 6.3 Debug Output

**Format**: Plain text, newline-terminated

**Log Levels**:
```c
#define LOG_ERROR   "[ERROR] "
#define LOG_WARNING "[WARN]  "
#define LOG_INFO    "[INFO]  "
#define LOG_DEBUG   "[DEBUG] "
```

**Example**:
```
[INFO]  TTC 2.0 Firmware v2.0.0
[INFO]  System clock: 80 MHz
[INFO]  Initializing radio...
[INFO]  Radio Si446x detected
[DEBUG] Radio config: freq=437.000 MHz, power=20 dBm
[INFO]  Startup complete
```

---

## 7. Power Monitor Interface (I2C)

### 7.1 Hardware Configuration

**I2C1** (shared with EPS)

| Signal | STM32 Pin | GPIO_PIN | Function |
|--------|-----------|----------|----------|
| SCL | PB8 | GPIO_PIN_24 | I2C1_SCL |
| SDA | PB9 | GPIO_PIN_25 | I2C1_SDA |

### 7.2 INA22x Configuration

**Slave Address**: 0x40 (7-bit)

**Registers**:
| Register | Offset | Size | Description |
|----------|--------|------|-------------|
| Configuration | 0x00 | 2 | Operating mode, ranges |
| Shunt Voltage | 0x01 | 2 | Voltage across shunt (raw) |
| Bus Voltage | 0x02 | 2 | Bus voltage (raw) |
| Power | 0x03 | 2 | Power (raw) |
| Current | 0x04 | 2 | Current (raw) |
| Calibration | 0x05 | 2 | Calibration value |

### 7.3 Reading Power

```c
/* Read bus voltage */
uint16_t raw_voltage;
uint8_t reg = 0x02;  /* Bus Voltage register */

HAL_I2C_Master_Transmit(&hi2c1, INA226_ADDR << 1, &reg, 1, 100);
HAL_I2C_Master_Receive(&hi2c1, INA226_ADDR << 1, (uint8_t*)&raw_voltage, 2, 100);

/* Convert to mV: LSB = 1.25 mV */
uint32_t voltage_mv = ((raw_voltage >> 3) * 125) / 100;
```

---

## 8. Temperature Sensor Interface

### 8.1 Hardware Configuration

**ADC1**

| Signal | STM32 Pin | GPIO_PIN | Function |
|--------|-----------|----------|----------|
| AIN | PC0 | GPIO_PIN_32 | ADC1_IN1 |

### 8.2 ADC Configuration

```c
/* ADC1 Configuration */
ADC_HandleTypeDef hadc1 = {
    .Instance = ADC1,
    .Init = {
        .ClockPrescaler = ADC_CLOCK_ASYNC_DIV4,
        .Resolution = ADC_RESOLUTION_12B,
        .DataAlign = ADC_DATAALIGN_RIGHT,
        .ScanConvMode = ADC_SCAN_DISABLE,
        .EOCSelection = ADC_EOC_SINGLE_CONV,
        .ContinuousConvMode = DISABLE,
        .NbrOfConversion = 1,
        .ExternalTrigConv = ADC_SOFTWARE_START
    }
};

/* Channel configuration */
ADC_ChannelConfTypeDef sConfig = {
    .Channel = ADC_CHANNEL_1,
    .Rank = ADC_REGULAR_RANK_1,
    .SamplingTime = ADC_SAMPLETIME_247CYCLES_5
};
```

### 8.3 Temperature Conversion

**TMP36 Sensor**:
- Output: 10 mV/°C
- Offset: 500 mV at 0°C
- Range: -40°C to +125°C

```c
/* Read ADC */
HAL_ADC_Start(&hadc1);
HAL_ADC_PollForConversion(&hadc1, 100);
uint16_t adc_value = HAL_ADC_GetValue(&hadc1);

/* Convert to voltage (mV) */
uint32_t voltage_mv = (adc_value * 3300) / 4096;

/* Convert to temperature (°C) */
int16_t temp_c = (voltage_mv - 500) / 10;
```

---

**End of Document**
