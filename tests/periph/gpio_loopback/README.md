# GPIO Loopback Test

## Description

This application tests the Peripheral GPIO API automatically using two
GPIOs A and B that are connected to each other, e.g. using a jumper wire.

The following functions are tested in both directions A -> B and B -> A:

- `gpio_init` with all modes `GPIO_IN`, `GPIO_IN_PD`, `GPIO_IN_PU`,
  `GPIO_IN_OD_PU`, `GPIO_IN_OUT`, `GPIO_OUT`, `GPIO_OD` and `GPIO_OD_PU`
- `gpio_read`, also for outputs where it has to return the last value
  written to the output
- `gpio_set`, `gpio_clear`, `gpio_toggle` and `gpio_write`
- `gpio_init_int` with `GPIO_RISING`, `GPIO_FALLING` and `GPIO_BOTH` as well
  as `gpio_irq_disable` and `gpio_irq_enable`, if the feature
  `periph_gpio_irq` is provided by the board

Modes that are not supported by the platform, i.e. for which `gpio_init`
returns an error, are skipped. The pins must be usable as input and output
and must support internal pull-up and pull-down resistors.

## Usage

The GPIOs are defined by `PORT_A`, `PIN_A`, `PORT_B` and `PIN_B` and are
used as `GPIO_PIN(PORT_A, PIN_A)` and `GPIO_PIN(PORT_B, PIN_B)`. By default,
GPIO18 and GPIO19 are used for ESP32 boards and GPIO4 and GPIO5 for all other
ESP32x boards, since GPIO18 to GPIO20 are used for USB or the SPI flash on
some ESP32x SoCs.

```
PIN_A=18 PIN_B=19 make BOARD=esp32-wroom-32 -C tests/periph/gpio_loopback flash test-with-config
```

Each check is reported with its description followed by `SUCCESS` or, in case
of an error, by `FAILED` and the line number. The test succeeds if the output
ends with `TEST SUCCEEDED`.
