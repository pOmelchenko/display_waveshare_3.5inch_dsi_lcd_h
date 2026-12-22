#include <stdio.h>
#include "esp_log.h"
#include "esp_timer.h"
#include "touch_bus.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "experiment.h"
#include "diag.h"

experiment_t lab;
static unsigned initial_errors, initial_underruns;
static int64_t next_cycle;

static void fault(const char *reason)
{
    lab.mode = FAULT;
    lab.remaining = 0;
    lab.failed++;
    printf("FAULT %s. Reset for a fresh host.\n", reason);
    status();
}

bool poll_touch(void)
{
    if (!lab.online) {
        return false;
    }
    unsigned held = lab.touch.count;
    touch_poll(&lab.touch);
    lab.polls++;
    if (held || lab.touch.count) {
        lab.activity = esp_timer_get_time();
    }
    return !held && lab.touch.count;
}

void enter_mode(display_mode_t mode)
{
    if (lab.mode != BASELINE) {
        puts("Wake first");
        return;
    }
    if (!video_marker(false)) {
        fault("marker");
        return;
    }
    for (unsigned i = 0; i < 20; i++) {
        vTaskDelay(1);
        poll_touch();
    }
    if (mode == BASELINE) {
        return;
    }
    lab.wake_us = 0;
    initial_errors = lab.touch.io_errors;
    initial_underruns = atomic_load(&underruns);
    int64_t start = esp_timer_get_time();
    if (mode == BLACK) {
        if (!video_marker(true)) {
            fault("black");
            return;
        }
    } else {
        if (!video_stop()) {
            fault("video stop");
            return;
        }
        if (lab.snapshots) {
            snapshot("after-stop");
        }
        if (mode != VIDEO_STOP && !phy_stop(false)) {
            fault("LP11");
            return;
        }
        if (mode == ULPS) {
            if (lab.snapshots) {
                snapshot("before-ulps");
            }
            if (!phy_ulps()) {
                fault("ULPS entry");
                return;
            }
        } else if (mode == PHY_OFF && !phy_off()) {
            fault("PHY shutdown");
            return;
        }
    }
    lab.entered = esp_timer_get_time();
    lab.entry_us = lab.entered - start;
    lab.mode = mode;
    if (!capturing) {
        status();
    }
}

void wake(void)
{
    if (lab.mode == BASELINE || lab.mode == FAULT) {
        status();
        return;
    }
    int64_t start = lab.touch_at ? lab.touch_at : esp_timer_get_time();
    if (lab.mode != BLACK) {
        if (!phy_wake(lab.mode)) {
            fault("PHY exit");
            return;
        }
        if (lab.mode == ULPS && lab.snapshots) {
            snapshot("after-ulps");
        }
        if (!video_start()) {
            fault("video restart");
            return;
        }
    }
    if (!video_frame() || !video_progress()) {
        fault("motion");
        return;
    }
    lab.mode = BASELINE;
    lab.activity = esp_timer_get_time();
    lab.wake_us = lab.activity - start;
    if (lab.touch.io_errors != initial_errors || atomic_load(&underruns) != initial_underruns) {
        lab.failed++;
        lab.remaining = 0;
    } else {
        lab.passed++;
        if (lab.remaining) {
            lab.remaining--;
        }
    }
    next_cycle = lab.activity + 200000;
    status();
    lab.touch_at = 0;
}

static bool probe_touch_bus(void)
{
    i2c_master_bus_handle_t bus = touch_bus_open();
    if (!bus) {
        return false;
    }
    const uint8_t probes[] = {0x2c, 0x2d, 0x45};
    for (unsigned i = 0; i < sizeof(probes); i++) {
        esp_err_t result = i2c_master_probe(bus, probes[i], 30);
        ESP_LOGI("touch", "address 0x%02x %s", probes[i], esp_err_to_name(result));
    }
    return touch_init(bus);
}

void experiment_run(esp_lcd_panel_handle_t panel, void **frames, atomic_uint *dma, atomic_uint *vsync)
{
    video_bind(panel, frames, dma, vsync);
    lab.online = probe_touch_bus();
    lab.activity = esp_timer_get_time();
    if (lab.mode == BASELINE && !video_progress()) {
        fault("initial video");
    }
    puts("35H experiment ready. Type help");
    status();
    puts("READY");
    for (;;) {
        command_poll();
        bool press = poll_touch();
        int64_t now = esp_timer_get_time();
        if (lab.mode == ULPS && lab.remaining && now - lab.entered >= 250000) {
            wake();
        } else if (lab.mode == ULPS && !lab.remaining && lab.touch_wake && press) {
            lab.touch_at = now;
            wake();
        } else if (lab.mode == BASELINE && lab.remaining && now >= next_cycle) {
            enter_mode(ULPS);
        } else if (lab.mode == BASELINE && !lab.remaining && lab.idle_s &&
                   !lab.touch.count && now - lab.activity >= lab.idle_s * 1000000LL) {
            enter_mode(ULPS);
        } else if (lab.mode == BASELINE || lab.mode == BLACK) {
            if (!ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(100))) {
                fault("DMA timeout");
            } else if (lab.mode == BASELINE && !video_frame()) {
                fault("submit");
            }
        } else {
            vTaskDelay(1);
        }
    }
}
