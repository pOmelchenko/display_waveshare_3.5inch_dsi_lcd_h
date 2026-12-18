#include <math.h>
#include <stdint.h>
#include <string.h>
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "motion.h"
#include "profile.h"
#include "touch.h"

enum { STEPS = 60, WHITE = 0xffffff, MINT = 0x41f5bb, SLATE = 0x254058, GOLD = 0xffc15a };
static int ring_x[STEPS], ring_y[STEPS];

static void rect(uint8_t *fb, int x, int y, int w, int h, unsigned color)
{
    for (int j = y; j < y + h; j++) {
        if (j < 0 || j >= HEIGHT) {
            continue;
        }
        for (int i = x; i < x + w; i++) {
            if (i >= 0 && i < WIDTH) {
                uint8_t *p = fb + 3 * (j * WIDTH + i);
                p[0] = color >> 16;
                p[1] = color >> 8;
                p[2] = color;
            }
        }
    }
}

static void disc(uint8_t *fb, int x, int y, int radius, unsigned color)
{
    for (int dy = -radius; dy <= radius; dy++) {
        int dx = (int)sqrtf(radius * radius - dy * dy);
        rect(fb, x - dx, y + dy, 2 * dx + 1, 1, color);
    }
}

// Three columns per glyph, top row first.
static void glyph(uint8_t *fb, int x, int y, unsigned bits, int scale, unsigned color)
{
    for (int i = 0; i < 15; i++) {
        if (bits & (1U << (14 - i))) {
            rect(fb, x + (i % 3) * scale, y + (i / 3) * scale, scale, scale, color);
        }
    }
}

static void digits(uint8_t *fb, int x, int y, unsigned value, int n, int scale, unsigned color)
{
    static const unsigned shapes[] = {
        075557, 026227, 071747, 071717, 055711, 074717, 074757, 071111, 075757, 075717
    };
    rect(fb, x, y, (4 * n - 1) * scale, 5 * scale, 0);
    for (int i = n - 1; i >= 0; i--, value /= 10) {
        glyph(fb, x + i * 4 * scale, y, shapes[value % 10], scale, color);
    }
}

void motion_paint(uint8_t *fb, unsigned phase, unsigned fps, const touch_state_t *touch,
                  const touch_state_t *old, bool online)
{
    for (unsigned i = 0; i < old->count; i++) {
        const contact_t *c = &old->contacts[i];
        rect(fb, (int)c->x - 37, (int)c->y - 37, 75, 75, 0);
    }
    for (int i = 0; i < STEPS; i++) {
        unsigned age = (phase + STEPS - i) % STEPS;
        int radius = age == 0 ? 9 : age < 9 ? 9 - age / 2 : i % 5 == 0 ? 5 : 3;
        disc(fb, ring_x[i], ring_y[i], 9, 0);
        disc(fb, ring_x[i], ring_y[i], radius, age == 0 ? WHITE : age < 9 ? MINT : SLATE);
    }
    digits(fb, 170, 272, fps, 2, 20, WHITE);
    glyph(fb, 207, 396, 074644, 6, MINT); // F
    glyph(fb, 231, 396, 075744, 6, MINT); // P
    glyph(fb, 255, 396, 074717, 6, MINT); // S
    // A linear frame marker and two-digit index for slow-motion recordings.
    rect(fb, 60, 562, 360, 12, SLATE);
    rect(fb, 60 + phase * 6, 562, 6, 12, WHITE);
    digits(fb, 219, 600, phase, 2, 6, MINT);
    for (int i = 0; i < 4; i++) {
        int x = i & 1 ? WIDTH - 40 : 39, y = i & 2 ? HEIGHT - 40 : 39;
        disc(fb, x, y, 16, !online ? GOLD : touch->corners & (1U << i) ? MINT : SLATE);
        disc(fb, x, y, 11, 0);
    }
    digits(fb, 104, 680, touch->contacts[0].x, 3, 8, touch->count ? GOLD : SLATE);
    digits(fb, 288, 680, touch->contacts[0].y, 3, 8, touch->count ? GOLD : SLATE);
    static const unsigned colors[TOUCH_MAX] = {GOLD, 0x68baff, 0xff6ead, MINT, 0xcda1ff};
    for (unsigned i = 0; i < TOUCH_MAX; i++) {
        disc(fb, 196 + 22 * i, 80, 7, i < touch->count ? WHITE : i < touch->peak ? MINT : SLATE);
    }
    for (unsigned i = 0; i < touch->count; i++) {
        const contact_t *c = &touch->contacts[i];
        disc(fb, c->x, c->y, 36, colors[c->id % TOUCH_MAX]);
        disc(fb, c->x, c->y, 31, 0);
        disc(fb, c->x, c->y, 5, WHITE);
    }
}

void motion_prepare(void **frames)
{
    for (int i = 0; i < STEPS; i++) {
        float a = i * 6.283185307f / STEPS;
        ring_x[i] = 240 + lroundf(180 * sinf(a));
        ring_y[i] = 335 - lroundf(180 * cosf(a));
    }
    for (unsigned i = 0; i < MOTION_BUFFERS; i++) {
        memset(frames[i], 0, WIDTH * HEIGHT * 3);
    }
}

void motion_run(esp_lcd_panel_handle_t panel, void **frames,
                atomic_uint *refreshes, atomic_uint *vsyncs)
{
    bool online = touch_init();
    if (!online) {
        ESP_LOGW("motion", "GT911 unavailable, continuing animation");
    }
    touch_state_t touch = {0}, previous[MOTION_BUFFERS] = {0};
    unsigned shown = 0, fps = 0, back = 1;
    ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
    unsigned start = atomic_load(refreshes);
    unsigned vstart = vsyncs ? atomic_load(vsyncs) : 0;
    int64_t since = esp_timer_get_time();
    for (;;) {
        // DMA has selected the next buffer. Rotate through three buffers so
        // the CPU can draw without changing the frame currently being read.
        unsigned now = atomic_load(refreshes);
        unsigned elapsed = now - start;
        if (elapsed >= 300) {
            int64_t stamp = esp_timer_get_time();
            unsigned vnow = vsyncs ? atomic_load(vsyncs) : 0;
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
        motion_paint(frames[back], now % STEPS, fps, &touch, &previous[back], online);
        previous[back] = touch;
        ESP_ERROR_CHECK(esp_lcd_panel_draw_bitmap(panel, 0, 0, WIDTH, HEIGHT, frames[back]));
        back = (back + 1) % MOTION_BUFFERS;
        shown++;
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
    }
}
