# BME280 Register Reference

## Key Registers

| Address | Name        | Access | Description                          |
|---------|-------------|--------|--------------------------------------|
| 0x88-9F | calib00-25  | R      | Temperature & pressure calibration   |
| 0xD0    | id          | R      | Chip ID (0x60)                       |
| 0xE0    | reset       | W      | Write 0xB6 for soft reset            |
| 0xE1-E7 | calib26-32  | R      | Humidity calibration                 |
| 0xF2    | ctrl_hum    | R/W    | Humidity oversampling [2:0]          |
| 0xF3    | status      | R      | Bit3=measuring, bit0=im_update       |
| 0xF4    | ctrl_meas   | R/W    | [7:5]=osrs_t [4:2]=osrs_p [1:0]=mode|
| 0xF5    | config      | R/W    | [7:5]=t_sb [4:2]=filter [0]=spi3w_en|
| 0xF7-F9 | press_msb   | R      | Raw pressure 20-bit                  |
| 0xFA-FC | temp_msb    | R      | Raw temperature 20-bit               |
| 0xFD-FE | hum_msb     | R      | Raw humidity 16-bit                  |

## ctrl_meas [0xF4]

```
[7:5] osrs_t  temperature oversampling
[4:2] osrs_p  pressure oversampling
[1:0] mode    00=sleep 01/10=forced 11=normal

Oversampling: 000=skip 001=x1 010=x2 011=x4 100=x8 101+=x16
```

## config [0xF5]

```
[7:5] t_sb    standby time in normal mode
[4:2] filter  IIR filter coefficient
[0]   spi3w_en 3-wire SPI (not used in I2C)
```

## Measurement Time (typical)

| Mode            | t_measure |
|-----------------|-----------|
| Humidity only   | 2.3 ms    |
| Temp only       | 2.3 ms    |
| Weather monitor | 5.5 ms    |
| Indoor nav      | 40 ms     |

## I2C Transaction Example

Read temperature register (3 bytes from 0xFA):

```
START → 0xEC(W) → ACK → 0xFA → REPEATED START → 0xED(R) → ACK
→ [MSB] → ACK → [LSB] → ACK → [XLSB] → NACK → STOP
```

Temperature reconstruction:

```c
int32_t adc_T = (raw[0] << 12) | (raw[1] << 4) | (raw[2] >> 4);
```
