BOARD ?= esp32-wroom-32

include ../Makefile.periph_common

# Two GPIOs PIN_A and PIN_B have to be connected, e.g. using a jumper wire.
# They are given as port and pin number, i.e. GPIO_PIN(PORT_A, PIN_A) and
# GPIO_PIN(PORT_B, PIN_B). Custom per-board pin configuration can be provided
# in a Makefile.$(BOARD) file.
-include Makefile.$(BOARD)

ifneq (,$(filter esp32-% esp32-wrover%,$(BOARD)))
  # default for ESP32 boards: GPIO18 and GPIO19 connected
  PIN_A ?= 18
  PIN_B ?= 19
else ifneq (,$(filter esp32%,$(BOARD)))
  # default for other ESP32x boards: GPIO4 and GPIO5 connected, GPIO18 to
  # GPIO20 are used for USB or the SPI flash on some of these SoCs
  PIN_A ?= 4
  PIN_B ?= 5
endif

PORT_A ?= 0
PORT_B ?= 0
PIN_A ?= 0
PIN_B ?= 1

FEATURES_REQUIRED += periph_gpio
FEATURES_OPTIONAL += periph_gpio_irq

USEMODULE += ztimer_usec

include $(RIOTBASE)/Makefile.include

CFLAGS += -DPORT_A=$(PORT_A) -DPIN_A=$(PIN_A)
CFLAGS += -DPORT_B=$(PORT_B) -DPIN_B=$(PIN_B)
