#include <stdio.h>
#include <string.h>
#include "esp_timer.h"
#include "esp_rom_sys.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "hal/mipi_dsi_brg_ll.h"
#include "hal/mipi_dsi_host_ll.h"
#include "experiment.h"
#include "motion.h"
#include "diag.h"

int64_t frame_end;
unsigned pattern;
#include "profile.h"

enum { RUNNING, LAST_FRAME, DRAINING, STOPPED };
static atomic_uint gate;
atomic_uint underruns;
static atomic_uint *dma, *vsync;
static esp_lcd_panel_handle_t panel;
static void **frames;
static touch_state_t previous[MOTION_BUFFERS];
static bool dirty[MOTION_BUFFERS];
static unsigned back, fps, last;
static int64_t stamp;

void video_bind(esp_lcd_panel_handle_t p, void **f, atomic_uint *d, atomic_uint *v)
{
    panel = p;
    frames = f;
    dma = d;
    vsync = v;
    back = 1;
}

// Called in the IDF transfer-complete ISR before the next descriptor is armed.
bool experiment_rearm(void)
{
    unsigned expected = LAST_FRAME;
    atomic_compare_exchange_strong(&gate, &expected, DRAINING);
    return expected == RUNNING;
}

void experiment_underrun(void)
{
    atomic_fetch_add(&underruns, 1);
}

// The last DMA completion can precede the end of active pixels in the FIFO.
void experiment_vsync(void)
{
    if (atomic_load(&gate) == DRAINING) {
        dsi_brg_dev_t *bridge = MIPI_DSI_LL_GET_BRG(0);
        mipi_dsi_brg_ll_enable_dpi_output(bridge, false);
        mipi_dsi_brg_ll_update_dpi_config(bridge);
        frame_end = esp_timer_get_time();
        pulse();
        atomic_store(&gate, STOPPED);
    }
}

bool video_stop(void)
{
    atomic_store(&gate, LAST_FRAME);
    int64_t end = esp_timer_get_time() + 120000;
    while (atomic_load(&gate) != STOPPED) {
        if (esp_timer_get_time() >= end) {
            return false;
        }
        ulTaskNotifyTake(pdTRUE, 1);
    }
    mipi_dsi_host_ll_enable_video_mode(MIPI_DSI_LL_GET_HOST(0), false);
    return phy_stop(true);
}

bool video_progress(void)
{
    unsigned d = atomic_load(dma), v = atomic_load(vsync);
    int64_t end = esp_timer_get_time() + 150000;
    while (atomic_load(dma) - d < 3 || atomic_load(vsync) - v < 3) {
        if (esp_timer_get_time() >= end) {
            return false;
        }
        ulTaskNotifyTake(pdTRUE, 1);
    }
    return true;
}

bool video_start(void)
{
    dsi_host_dev_t *host = MIPI_DSI_LL_GET_HOST(0);
    mipi_dsi_host_ll_power_on_off(host, false);
    esp_rom_delay_us(100);
    mipi_dsi_host_ll_enable_video_mode(host, false);
    mipi_dsi_host_ll_power_on_off(host, true);
    if (!phy_stop(true)) {
        return false;
    }
    // Discard any residual RGB888 byte phase and reset the bridge counters.
    dsi_brg_dev_t *bridge = MIPI_DSI_LL_GET_BRG(0);
    printf("DPI fifo before restart=%u\n", (unsigned)mipi_dsi_brg_ll_get_fifo_depth(bridge));
    mipi_dsi_brg_ll_reset(bridge);
    mipi_dsi_brg_ll_enable(bridge, true);
    mipi_dsi_brg_ll_update_dpi_config(bridge);
    mipi_dsi_brg_ll_enable_interrupt(bridge, MIPI_DSI_BRG_LL_EVENT_VSYNC, true);
    atomic_store(&gate, RUNNING);
    back = 1;
    stamp = 0;
    pulse();
    bool ok = esp_lcd_panel_init(panel) == ESP_OK && video_progress();
    if (ok) {
        pulse();
    }
    return ok;
}

static bool submit(void)
{
    esp_err_t ret = esp_lcd_panel_draw_bitmap(panel, 0, 0, WIDTH, HEIGHT, frames[back]);
    back = (back + 1) % MOTION_BUFFERS;
    return ret == ESP_OK;
}

bool video_marker(bool black)
{
    if (black || pattern) {
        uint8_t *rgb = frames[back];
        for (unsigned i = 0; i < WIDTH * HEIGHT * 3; i++) {
            rgb[i] = !black && (pattern == 4 || pattern == i % 3 + 1) ? 255 : 0;
        }
    } else {
        draw_cross(frames[back]);
    }
    // Clear this whole buffer when it rejoins the interactive rotation.
    dirty[back] = true;
    return submit() && video_progress();
}

bool video_frame(void)
{
    int64_t now = esp_timer_get_time();
    unsigned n = atomic_load(dma);
    if (!stamp || now - stamp >= 1000000) {
        if (stamp) {
            fps = ((n - last) * 1000000ULL + (now - stamp) / 2) / (now - stamp);
        }
        stamp = now;
        last = n;
    }
    if (dirty[back]) {
        memset(frames[back], 0, WIDTH * HEIGHT * 3);
        previous[back].count = 0;
        dirty[back] = false;
    }
    motion_paint(frames[back], n % 60, fps, &lab.touch, &previous[back], lab.online);
    previous[back] = lab.touch;
    return submit();
}

void video_stats(void)
{
    printf("dma=%u vsync=%u gate=%u fps=%u underruns=%u\n", atomic_load(dma),
           atomic_load(vsync), atomic_load(&gate), atomic_load(&gate) == RUNNING ? fps : 0, atomic_load(&underruns));
}
