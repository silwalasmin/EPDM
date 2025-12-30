# EPDM - Earth's Magnetic Field Data Monitor

Reads RM3100 magnetometer data and outputs to UART.

## Files Added

```
nuttx/
├── drivers/sensors/
│   └── rm3100.c
└── include/nuttx/sensors/
    └── rm3100.h

apps/
└── examples/epdm/
    ├── epdm_main.c
    ├── Makefile
    ├── Make.defs
    └── Kconfig

boards/arm/stm32/stm32f103-minimum/src/
├── stm32_bringup.c  (modified)
└── stm32_spi.c      (modified)
```

## Config

```
CONFIG_STM32_SPI1=y
CONFIG_SENSORS_RM3100=y
CONFIG_EXAMPLES_EPDM=y
```

## Usage

```
nsh> epdm
```

## Output

```
Mag: X=31353.05 Y=-22245.48 Z=22088.46 |B|=44337.07 mG
```
