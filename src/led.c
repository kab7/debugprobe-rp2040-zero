/*
 * The MIT License (MIT)
 *
 * Copyright (c) 2026
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
 * THE SOFTWARE.
 *
 */

#include "led.h"

#ifdef DEBUG_ON_ZERO

#include <stdint.h>

#include "hardware/clocks.h"
#include "hardware/pio.h"
#include "pico/platform.h"
#include "probe_config.h"
#include "ws2812.pio.h"

static PIO led_pio;
static uint led_sm;
static uint led_offset;
static bool rgb_initialized;
static uint8_t usb_red = 0x10;
static bool dap_connected;
static uint8_t uart_rx_ticks;

static void probe_rgb_write(void) {
    uint8_t red = usb_red;
    uint8_t green = dap_connected ? 0x60 : 0x00;
    uint8_t blue = uart_rx_ticks ? 0xff : 0x00;
    uint32_t pixel_grb = ((uint32_t)green << 16) | ((uint32_t)red << 8) | blue;

    pio_sm_put_blocking(led_pio, led_sm, pixel_grb << 8u);
}

void probe_rgb_init(void) {
    if (rgb_initialized) {
        return;
    }

    bool success = pio_claim_free_sm_and_add_program_for_gpio_range(
            &ws2812_program, &led_pio, &led_sm, &led_offset, PROBE_RGB_LED_PIN, 1, true);
    hard_assert(success);
    ws2812_program_init(led_pio, led_sm, led_offset, PROBE_RGB_LED_PIN, 800000, false);
    rgb_initialized = true;
    probe_rgb_write();
}

void probe_rgb_set_usb_ready(bool ready) {
    probe_rgb_init();
    usb_red = ready ? 0x80 : 0x10;
    probe_rgb_write();
}

void probe_rgb_set_dap_connected(bool connected) {
    probe_rgb_init();
    dap_connected = connected;
    probe_rgb_write();
}

void probe_rgb_signal_uart_rx(void) {
    probe_rgb_init();
    uart_rx_ticks = 5;
    probe_rgb_write();
}

void probe_rgb_clear_uart_rx(void) {
    probe_rgb_init();
    uart_rx_ticks = 0;
    probe_rgb_write();
}

void probe_rgb_tick(void) {
    if (!rgb_initialized || !uart_rx_ticks) {
        return;
    }

    uart_rx_ticks--;
    probe_rgb_write();
}

#else

void probe_rgb_init(void) {}
void probe_rgb_set_usb_ready(bool ready) {(void)ready;}
void probe_rgb_set_dap_connected(bool connected) {(void)connected;}
void probe_rgb_signal_uart_rx(void) {}
void probe_rgb_clear_uart_rx(void) {}
void probe_rgb_tick(void) {}

#endif
