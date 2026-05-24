# STM32 I2C Sensor Interface — BME280

Driver and application for reading temperature, pressure, and humidity from a Bosch BME280 sensor using the STM32 HAL I2C peripheral. Targets the STM32F4 family (tested on NUCLEO-F446RE).

## Features

- Full BME280 driver: init, read, soft reset, mode control
- All oversampling options (x1, x2, x4, x8, x16) configurable at init
- IIR filter and standby time configurable
- Forced mode and Normal mode support
- Compensated output using Bosch's integer/fixed-point formulas
- UART output at 115200 baud for serial monitor

## Hardware Connections

| BME280 Pin | STM32 Pin | Function     |
|------------|-----------|--------------|
| VCC        | 3.3V      | Power        |
| GND        | GND       | Ground       |
| SDA        | PB7       | I2C1 SDA     |
| SCL        | PB6       | I2C1 SCL     |
| SDO        | GND       | Address 0x76 |
| CSB        | 3.3V      | I2C mode     |

UART output on PA2 (USART2 TX) at 115200 8N1 — connects via USB on Nucleo.

## Directory Structure

```
stm32-i2c-sensor-interface/
├── Core/
│   ├── Inc/
│   │   ├── bme280.h    # Driver header: types, registers, API
│   │   └── main.h
│   └── Src/
│       ├── bme280.c    # Driver implementation + compensation formulas
│       └── main.c      # Application: init, read loop, UART print
└── docs/
    └── sensor_registers.md
```

## API

```c
/* Initialise sensor */
bme280_config_t cfg = {
    .os_temp  = BME280_OS_X2,
    .os_press = BME280_OS_X4,
    .os_hum   = BME280_OS_X1,
    .mode     = BME280_MODE_NORMAL,
    .standby  = BME280_STANDBY_1000MS,
    .filter   = BME280_FILTER_4
};
bme280_init(&sensor, &hi2c1, BME280_ADDR_LOW, &cfg);

/* Read compensated values */
bme280_data_t data;
bme280_read(&sensor, &data);
// data.temperature  → °C
// data.pressure     → hPa
// data.humidity     → %RH
```

## Serial Output Example

```
BME280 initialised — reading every 2s
T: 24.53 C  P: 1013.25 hPa  H: 48.2 %RH
T: 24.54 C  P: 1013.24 hPa  H: 48.1 %RH
```

## Build

Open the project in STM32CubeIDE, add `Core/Src/bme280.c` to the build, include `Core/Inc/` in the include path, and build for your target.

Alternatively with arm-none-eabi-gcc:

```bash
arm-none-eabi-gcc -mcpu=cortex-m4 -mfpu=fpv4-sp-d16 -mfloat-abi=hard \
  -DSTM32F446xx -I Core/Inc -I Drivers/STM32F4xx_HAL_Driver/Inc \
  Core/Src/*.c -o sensor.elf
```

## Dependencies

- STM32F4 HAL (available via STM32CubeMX or STM32CubeIDE)
- No external libraries required

## License

MIT
