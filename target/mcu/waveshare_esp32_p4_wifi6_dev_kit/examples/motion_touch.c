#include "esp_log.h"
#include "esp_timer.h"
#include "display.h"
#include "profile.h"
#include "touch_bus.h"

void app_main(void)
{
    static display_t display;
    display_start(&display);
    ESP_LOGI("ws35h", "480x800 RGB888, motion and touch. Video started.");

    bool online = touch_init(touch_bus_open());
    if (!online) {
        ESP_LOGW("motion", "GT911 unavailable, continuing animation");
    }
    touch_state_t touch = {0}, previous[MOTION_BUFFERS] = {0};
    unsigned shown = 0, fps = 0, back = 1;
    ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
    unsigned start = atomic_load(&display.refreshes);
    unsigned vstart = atomic_load(&display.vsyncs);
    int64_t since = esp_timer_get_time();
    for (;;) {
        // DMA has selected the next buffer. Rotate through three buffers so
        // the CPU can draw without changing the frame currently being read.
        unsigned now = atomic_load(&display.refreshes);
        unsigned elapsed = now - start;
        if (elapsed >= 300) {
            int64_t stamp = esp_timer_get_time();
            unsigned vnow = atomic_load(&display.vsyncs);
            unsigned us = (unsigned)(stamp - since);
            fps = (unsigned)((shown * 1000000ULL + us / 2) / us);
            ESP_LOGI("motion", "us=%u dma=%u vsync=%u submitted=%u down/up=%u/%u contacts=%u peak=%u "
                     "corners=%x edges=%u io=%u invalid=%u",
                     us, elapsed, vnow - vstart, shown, touch.presses, touch.releases,
                     touch.count, touch.peak, touch.corners, touch.edges, touch.io_errors, touch.invalid);
            start = now;
            since = stamp;
            vstart = vnow;
            shown = 0;
        }
        if (online) {
            touch_poll(&touch);
        }
        motion_paint(display.frames[back], now % MOTION_STEPS, fps, &touch, &previous[back], online);
        previous[back] = touch;
        ESP_ERROR_CHECK(esp_lcd_panel_draw_bitmap(display.panel, 0, 0, WIDTH, HEIGHT,
                                                  display.frames[back]));
        back = (back + 1) % MOTION_BUFFERS;
        shown++;
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
    }
}
