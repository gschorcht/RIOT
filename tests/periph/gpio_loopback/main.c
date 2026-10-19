/*
 * SPDX-FileCopyrightText: 2026 Gunar Schorcht
 * SPDX-License-Identifier: LGPL-2.1-only
 */

/**
 * @ingroup     tests
 * @{
 *
 * @file
 * @brief       Automated loopback test for the Peripheral GPIO API
 *
 * The test uses two GPIOs PIN_A and PIN_B that are connected to each other.
 * It tests all GPIO modes, the functions gpio_read, gpio_set, gpio_clear,
 * gpio_toggle and gpio_write and, if the feature `periph_gpio_irq` is
 * provided, the interrupt functions in both directions A -> B and B -> A.
 *
 * @author      Gunar Schorcht <gunar@schorcht.net>
 * @}
 */

#include <stdbool.h>
#include <stdio.h>

#include "periph/gpio.h"
#include "ztimer.h"

#ifndef PORT_A
#define PORT_A          0
#endif
#ifndef PIN_A
#define PIN_A           0
#endif
#ifndef PORT_B
#define PORT_B          0
#endif
#ifndef PIN_B
#define PIN_B           1
#endif

/* time in us to settle the signal level, has to be long enough for weak
 * internal pull resistors */
#ifndef SETTLE_TIME_US
#define SETTLE_TIME_US  1000
#endif

static const gpio_t pin_a = GPIO_PIN(PORT_A, PIN_A);
static const gpio_t pin_b = GPIO_PIN(PORT_B, PIN_B);

static unsigned _errors;
static unsigned _checks;

static void _settle(void)
{
    ztimer_sleep(ZTIMER_USEC, SETTLE_TIME_US);
}

static void _check(bool cond, const char *desc, unsigned line)
{
    _checks++;
    if (cond) {
        printf("    %s: SUCCESS\n", desc);
    }
    else {
        _errors++;
        printf("    %s: FAILED (line %u)\n", desc, line);
    }
}

#define CHECK(cond, desc)   _check((cond), (desc), __LINE__)

/* check the level read from a pin */
#define CHECK_LEVEL(pin, level, desc) \
    CHECK(gpio_read(pin) == (level), desc)

static const char *_name(gpio_t pin)
{
    return (pin == pin_a) ? "A" : "B";
}

static bool _init(gpio_t pin, gpio_mode_t mode, const char *mode_str)
{
    if (gpio_init(pin, mode) != 0) {
        printf("    %s: mode %s not supported, skipped\n", _name(pin), mode_str);
        return false;
    }
    return true;
}

#define INIT(pin, mode) _init((pin), (mode), #mode)

static void test_push_pull(gpio_t out, gpio_t in)
{
    printf("\n[push-pull] %s: GPIO_OUT -> %s: GPIO_IN\n", _name(out), _name(in));

    if (!INIT(in, GPIO_IN) || !INIT(out, GPIO_OUT)) {
        return;
    }

    gpio_clear(out);
    _settle();
    CHECK_LEVEL(in, false, "gpio_clear: input is LOW");
    CHECK_LEVEL(out, false, "gpio_clear: output reads back LOW");

    gpio_set(out);
    _settle();
    CHECK_LEVEL(in, true, "gpio_set: input is HIGH");
    CHECK_LEVEL(out, true, "gpio_set: output reads back HIGH");

    gpio_toggle(out);
    _settle();
    CHECK_LEVEL(in, false, "gpio_toggle: input is LOW");
    CHECK_LEVEL(out, false, "gpio_toggle: output reads back LOW");

    gpio_toggle(out);
    _settle();
    CHECK_LEVEL(in, true, "gpio_toggle: input is HIGH");
    CHECK_LEVEL(out, true, "gpio_toggle: output reads back HIGH");

    gpio_write(out, false);
    _settle();
    CHECK_LEVEL(in, false, "gpio_write(false): input is LOW");
    CHECK_LEVEL(out, false, "gpio_write(false): output reads back LOW");

    gpio_write(out, true);
    _settle();
    CHECK_LEVEL(in, true, "gpio_write(true): input is HIGH");
    CHECK_LEVEL(out, true, "gpio_write(true): output reads back HIGH");
}

static void test_in_out(gpio_t out, gpio_t in)
{
    printf("\n[in-out] %s: GPIO_IN_OUT -> %s: GPIO_IN\n", _name(out), _name(in));

    if (!INIT(in, GPIO_IN) || !INIT(out, GPIO_IN_OUT)) {
        return;
    }

    gpio_clear(out);
    _settle();
    CHECK_LEVEL(in, false, "gpio_clear: input is LOW");
    CHECK_LEVEL(out, false, "gpio_clear: pin level LOW");

    gpio_set(out);
    _settle();
    CHECK_LEVEL(in, true, "gpio_set: input is HIGH");
    CHECK_LEVEL(out, true, "gpio_set: pin level HIGH");
}

static void test_pull(gpio_t in, gpio_t other)
{
    printf("\n[pull] %s: GPIO_IN_PU/GPIO_IN_PD, %s: GPIO_IN (floating)\n",
           _name(in), _name(other));

    if (!INIT(other, GPIO_IN)) {
        return;
    }

    if (INIT(in, GPIO_IN_PU)) {
        _settle();
        CHECK_LEVEL(in, true, "GPIO_IN_PU: input is HIGH");
        CHECK_LEVEL(other, true, "GPIO_IN_PU: other input is HIGH");
    }

    if (INIT(in, GPIO_IN_PD)) {
        _settle();
        CHECK_LEVEL(in, false, "GPIO_IN_PD: input is LOW");
        CHECK_LEVEL(other, false, "GPIO_IN_PD: other input is LOW");
    }
}

static void test_open_drain(gpio_t out, gpio_t in)
{
    printf("\n[open-drain] %s: GPIO_OD -> %s: GPIO_IN_PU\n", _name(out), _name(in));

    if (INIT(in, GPIO_IN_PU) && INIT(out, GPIO_OD)) {
        gpio_clear(out);
        _settle();
        CHECK_LEVEL(in, false, "gpio_clear: input is LOW");
        CHECK_LEVEL(out, false, "gpio_clear: output reads back LOW");

        gpio_set(out);
        _settle();
        CHECK_LEVEL(in, true, "gpio_set: input is HIGH (pull-up of input)");
        CHECK_LEVEL(out, true, "gpio_set: output reads back HIGH");
    }

    printf("\n[open-drain] %s: GPIO_OD_PU -> %s: GPIO_IN\n", _name(out), _name(in));

    if (INIT(in, GPIO_IN) && INIT(out, GPIO_OD_PU)) {
        gpio_clear(out);
        _settle();
        CHECK_LEVEL(in, false, "gpio_clear: input is LOW");
        CHECK_LEVEL(out, false, "gpio_clear: output reads back LOW");

        gpio_set(out);
        _settle();
        CHECK_LEVEL(in, true, "gpio_set: input is HIGH (pull-up of output)");
        CHECK_LEVEL(out, true, "gpio_set: output reads back HIGH");
    }

    printf("\n[open-drain] %s: GPIO_IN_OD_PU <-> %s: GPIO_IN / GPIO_OUT\n",
           _name(out), _name(in));

    if (INIT(in, GPIO_IN) && INIT(out, GPIO_IN_OD_PU)) {
        gpio_clear(out);
        _settle();
        CHECK_LEVEL(in, false, "gpio_clear: input is LOW");
        CHECK_LEVEL(out, false, "gpio_clear: pin level LOW");

        gpio_set(out);
        _settle();
        CHECK_LEVEL(in, true, "gpio_set: input is HIGH (pull-up of output)");
        CHECK_LEVEL(out, true, "gpio_set: pin level HIGH");

        /* the released open-drain output has to read the level driven by
         * the other pin */
        if (INIT(in, GPIO_OUT)) {
            gpio_clear(in);
            _settle();
            CHECK_LEVEL(out, false, "other pin drives LOW: pin level LOW");
            gpio_set(in);
            _settle();
            CHECK_LEVEL(out, true, "other pin drives HIGH: pin level HIGH");
        }
    }
}

#if IS_USED(MODULE_PERIPH_GPIO_IRQ)

static volatile unsigned _irq_count;

static void _irq_cb(void *arg)
{
    (void)arg;
    _irq_count++;
}

static void _toggle_n(gpio_t out, unsigned n)
{
    for (unsigned i = 0; i < n; i++) {
        gpio_toggle(out);
        _settle();
    }
}

static void test_irq(gpio_t out, gpio_t in)
{
    printf("\n[irq] %s: GPIO_OUT -> %s: GPIO_IN with interrupt\n",
           _name(out), _name(in));

    if (!INIT(out, GPIO_OUT)) {
        return;
    }

    /* rising edge */
    gpio_clear(out);
    _settle();
    if (gpio_init_int(in, GPIO_IN, GPIO_RISING, _irq_cb, NULL) != 0) {
        printf("    gpio_init_int failed, skipped\n");
        return;
    }
    _settle();
    _irq_count = 0;
    _toggle_n(out, 4);  /* 2 rising and 2 falling edges */
    printf("    GPIO_RISING: %u interrupts\n", _irq_count);
    CHECK(_irq_count == 2, "GPIO_RISING: 2 interrupts for 4 toggles");

    /* falling edge */
    gpio_irq_disable(in);
    gpio_init_int(in, GPIO_IN, GPIO_FALLING, _irq_cb, NULL);
    _settle();
    _irq_count = 0;
    _toggle_n(out, 4);
    printf("    GPIO_FALLING: %u interrupts\n", _irq_count);
    CHECK(_irq_count == 2, "GPIO_FALLING: 2 interrupts for 4 toggles");

    /* both edges */
    gpio_irq_disable(in);
    gpio_init_int(in, GPIO_IN, GPIO_BOTH, _irq_cb, NULL);
    _settle();
    _irq_count = 0;
    _toggle_n(out, 4);
    printf("    GPIO_BOTH: %u interrupts\n", _irq_count);
    CHECK(_irq_count == 4, "GPIO_BOTH: 4 interrupts for 4 toggles");

    /* disabled interrupt */
    gpio_irq_disable(in);
    _irq_count = 0;
    _toggle_n(out, 4);
    printf("    disabled: %u interrupts\n", _irq_count);
    CHECK(_irq_count == 0, "gpio_irq_disable: no interrupts");

    /* re-enabled interrupt, interrupts that occurred while disabled may or
     * may not be fired on enable, so reset the counter afterwards */
    gpio_irq_enable(in);
    _settle();
    _irq_count = 0;
    _toggle_n(out, 4);
    printf("    re-enabled: %u interrupts\n", _irq_count);
    CHECK(_irq_count == 4, "gpio_irq_enable: 4 interrupts for 4 toggles");

    gpio_irq_disable(in);
}

#endif /* IS_USED(MODULE_PERIPH_GPIO_IRQ) */

static void run_tests(gpio_t out, gpio_t in)
{
    test_push_pull(out, in);
    test_in_out(out, in);
    test_pull(in, out);
    test_open_drain(out, in);
#if IS_USED(MODULE_PERIPH_GPIO_IRQ)
    test_irq(out, in);
#endif
}

int main(void)
{
    puts("GPIO loopback test\n");
    printf("A = GPIO_PIN(%u, %u) and B = GPIO_PIN(%u, %u) have to be connected\n",
           PORT_A, PIN_A, PORT_B, PIN_B);
#if IS_USED(MODULE_ESP_IDF_GPIO_HAL)
    puts("module esp_idf_gpio_hal is used");
#endif
#if !IS_USED(MODULE_PERIPH_GPIO_IRQ)
    puts("feature periph_gpio_irq not used, interrupt tests are skipped");
#endif

    run_tests(pin_a, pin_b);
    run_tests(pin_b, pin_a);

    /* leave both pins in a safe state */
    gpio_init(pin_a, GPIO_IN);
    gpio_init(pin_b, GPIO_IN);

    printf("\n%u checks, %u errors\n", _checks, _errors);
    puts(_errors ? "TEST FAILED" : "TEST SUCCEEDED");

    return 0;
}
