#pragma once

#include <stdbool.h>
#include <stdatomic.h>
#include "esp_lcd_panel_ops.h"
#include "touch.h"

typedef enum { BASELINE, BLACK, VIDEO_STOP, LP11, ULPS, PHY_OFF, FAULT } display_mode_t;
typedef struct {
    display_mode_t mode;
    touch_state_t touch;
    bool online, touch_wake, snapshots;
    unsigned idle_s, remaining, passed, failed;
    int64_t activity, entered, touch_at, entry_us, wake_us;
    unsigned polls, dsi_errors, resets;
    unsigned st0, st1;
} experiment_t;

extern experiment_t lab;
extern atomic_uint underruns;

void experiment_run(esp_lcd_panel_handle_t panel, void **frames,
                    atomic_uint *dma, atomic_uint *vsync);
void experiment_vsync(void);
bool experiment_rearm(void);
void experiment_underrun(void);
bool video_stop(void);
bool video_start(void);
bool video_marker(bool black);
bool video_frame(void);
void video_stats(void);
bool phy_stop(bool hs);
bool phy_ulps(void);
bool phy_off(void);
bool phy_wake(display_mode_t from);
bool phy_can_read(void);
bool phy_in_ulps(void);
void phy_stats(void);
void snapshot(const char *stage);
void dsi_errors(void);
void status(void);
void command_poll(void);
void enter_mode(display_mode_t mode);
void wake(void);

void video_bind(esp_lcd_panel_handle_t panel, void **frames, atomic_uint *dma, atomic_uint *vsync);
bool video_progress(void);
