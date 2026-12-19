#include "esp_log.h"
#include "display.h"

void app_main(void)
{
    static display_t display;
    display_start(&display);
    ESP_LOGI("ws35h", "480x800 RGB888, steady white cross on green. Video started.");
    unsigned last = 0;
    for (;;) {
        vTaskDelay(pdMS_TO_TICKS(5000));
        unsigned now = atomic_load_explicit(&display.refreshes, memory_order_relaxed);
        ESP_LOGI("ws35h", "Host refreshes in 5 s: %u", now - last);
        last = now;
    }
}
