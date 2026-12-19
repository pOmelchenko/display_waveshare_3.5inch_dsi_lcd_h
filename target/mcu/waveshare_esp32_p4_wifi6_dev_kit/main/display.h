#pragma once

#include <stdatomic.h>
#include "esp_lcd_mipi_dsi.h"
#include "esp_lcd_panel_ops.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "motion.h"

// Keep this zero-initialized object alive for the lifetime of the callbacks.
typedef struct {
    esp_lcd_dsi_bus_handle_t bus;
    float pixel_mhz;
    esp_lcd_panel_handle_t panel;
    void *frames[MOTION_BUFFERS];
    atomic_uint refreshes, vsyncs;
    TaskHandle_t task;
    // Called in the VSYNC ISR before incrementing vsyncs.
    void (*on_vsync)(void);
} display_t;

void display_start(display_t *display);

// Staged startup for applications that need access before the first frame.
void display_create_bus(display_t *display, bool force_hs);
void display_prepare(display_t *display);
void display_log_config(void);
