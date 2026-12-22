#include <inttypes.h>
#include <stdatomic.h>
#include <stdint.h>
#include "esp_idf_version.h"
#if ESP_IDF_VERSION >= ESP_IDF_VERSION_VAL(6, 1, 0)
#include "esp_private/esp_clk_tree_common.h"
#else
#include "clk_ctrl_os.h"
#endif
#include "esp_cache.h"
#include "esp_clk_tree.h"
#include "esp_err.h"
#include "esp_lcd_mipi_dsi.h"
#include "esp_lcd_panel_ops.h"
#include "esp_ldo_regulator.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "hal/mipi_dsi_host_ll.h"

#include "profile.h"
#include "display.h"

static const char *const TAG = "ws35h";

#if WS35H_INTERACTIVE && ESP_IDF_VERSION >= ESP_IDF_VERSION_VAL(6, 1, 0)
static bool count_vsync(esp_lcd_panel_handle_t panel,
                        esp_lcd_dpi_panel_event_data_t *event, void *ctx)
{
    display_t *display = ctx;
    if (display->on_vsync) {
        display->on_vsync();
    }
    atomic_fetch_add_explicit(&display->vsyncs, 1, memory_order_relaxed);
    return false;
}
#endif

static bool count_refresh(esp_lcd_panel_handle_t panel,
                          esp_lcd_dpi_panel_event_data_t *event, void *ctx)
{
    display_t *display = ctx;
    atomic_fetch_add_explicit(&display->refreshes, 1, memory_order_relaxed);
    BaseType_t wake = pdFALSE;
    if (display->task) {
        vTaskNotifyGiveFromISR(display->task, &wake);
    }
    return wake == pdTRUE;
}

void draw_cross(uint8_t *frame)
{
    for (int y = 0; y < HEIGHT; y++) {
        for (int x = 0; x < WIDTH; x++) {
            bool white = (x >= WIDTH / 2 - 8 && x < WIDTH / 2 + 8) ||
                         (y >= HEIGHT / 2 - 8 && y < HEIGHT / 2 + 8);
            *frame++ = white ? 255 : 0;
            *frame++ = white ? 255 : 96;
            *frame++ = white ? 255 : 0;
        }
    }
}

void display_create_bus(display_t *display, bool force_hs)
{
    ESP_LOGI(TAG, "35H display test. Enabling internal D-PHY power.");
    esp_ldo_channel_handle_t phy_power;
    const esp_ldo_channel_config_t ldo = { .chan_id = 3, .voltage_mv = 2500 };
    ESP_ERROR_CHECK(esp_ldo_acquire_channel(&ldo, &phy_power));

    // Share the programmable reference between DPI and the PHY.
    // Both clocks stay enabled for the lifetime of the test.
    uint32_t reference_hz;
#if ESP_IDF_VERSION >= ESP_IDF_VERSION_VAL(6, 1, 0)
    ESP_ERROR_CHECK(esp_clk_tree_enable_src(SOC_MOD_CLK_APLL, true));
    ESP_ERROR_CHECK(esp_clk_tree_src_set_freq_hz(SOC_MOD_CLK_APLL, DOT_CLOCK_HZ, &reference_hz));
#else
    periph_rtc_apll_acquire();
    ESP_ERROR_CHECK(periph_rtc_apll_freq_set(DOT_CLOCK_HZ, &reference_hz));
#endif
    ESP_ERROR_CHECK(esp_clk_tree_src_get_freq_hz(SOC_MOD_CLK_APLL,
                    ESP_CLK_TREE_SRC_FREQ_PRECISION_CACHED, &reference_hz));
    const float pixel_mhz = (float)reference_hz / 1000.0f / 1000.0f;
    ESP_LOGI(TAG, "profile=%s target=%d Hz APLL=%" PRIu32 " Hz H=%d/%d/%d V=%d/%d/%d",
             WS35H_NAME, DOT_CLOCK_HZ, reference_hz, HFP, HSA, HBP, VFP, VSA, VBP);
    const esp_lcd_dsi_bus_config_t bus_config = {
        .bus_id = 0,
        .num_data_lanes = 1,
        .phy_clk_src = MIPI_DSI_PHY_PLLREF_CLK_SRC_APLL,
        // The IDF PLL search floors the trial multiplier before evaluating it.
        // A 1 kbit/s margin ensures it includes the exact 24:1 ratio.
        .lane_bit_rate_mbps = pixel_mhz * 24.0f + 0.001f,
#if ESP_IDF_VERSION >= ESP_IDF_VERSION_VAL(6, 1, 0)
        .flags.clock_lane_force_hs = force_hs,
#endif
    };
    display->pixel_mhz = pixel_mhz;
    ESP_ERROR_CHECK(esp_lcd_new_dsi_bus(&bus_config, &display->bus));
}

void display_prepare(display_t *display)
{
    const esp_lcd_dpi_panel_config_t dpi = {
        .virtual_channel = 0,
        .dpi_clk_src = MIPI_DSI_DPI_CLK_SRC_APLL,
        .dpi_clock_freq_mhz = display->pixel_mhz,
        .in_color_format = LCD_COLOR_FMT_RGB888,
        .out_color_format = LCD_COLOR_FMT_RGB888,
        .num_fbs = WS35H_INTERACTIVE ? MOTION_BUFFERS : 1,
#if ESP_IDF_VERSION >= ESP_IDF_VERSION_VAL(6, 1, 0)
        .video_burst_type = BURST ? MIPI_DSI_VIDEO_BURST_WITH_SYNC_PULSES
                                  : MIPI_DSI_VIDEO_NON_BURST_WITH_SYNC_EVENTS,
        .flags.disable_frame_ack = 1,
#endif
        .video_timing = {
            .h_size = WIDTH, .hsync_front_porch = HFP,
            .hsync_pulse_width = HSA, .hsync_back_porch = HBP,
            .v_size = HEIGHT, .vsync_front_porch = VFP,
            .vsync_pulse_width = VSA, .vsync_back_porch = VBP,
        },
        // Start with vertical and command LP disabled in every comparison.
        .flags.disable_lp = 1,
    };
    ESP_ERROR_CHECK(esp_lcd_new_panel_dpi(display->bus, &dpi, &display->panel));
    esp_lcd_panel_handle_t panel = display->panel;

    // Override the driver defaults after DPI setup, before video starts.
    dsi_host_dev_t *host = MIPI_DSI_LL_GET_HOST(0);
#if ESP_IDF_VERSION < ESP_IDF_VERSION_VAL(6, 1, 0)
    mipi_dsi_host_ll_dpi_set_video_burst_type(host,
        BURST ? MIPI_DSI_LL_VIDEO_BURST_WITH_SYNC_PULSES
              : MIPI_DSI_LL_VIDEO_NON_BURST_WITH_SYNC_EVENTS);
    mipi_dsi_host_ll_dpi_enable_frame_ack(host, false);
#endif
    mipi_dsi_host_ll_dpi_enable_lp_horizontal_timing(host, HORIZONTAL_LP, HORIZONTAL_LP);
    mipi_dsi_host_ll_dpi_enable_lp_vertical_timing(host, VERTICAL_LP, VERTICAL_LP,
                                                   VERTICAL_LP, VERTICAL_LP);
    mipi_dsi_host_ll_enable_tx_eotp(host, TX_EOTP, false);

    void **frames = display->frames;
#if WS35H_INTERACTIVE
    ESP_ERROR_CHECK(esp_lcd_dpi_panel_get_frame_buffer(panel, MOTION_BUFFERS,
                                                      &frames[0], &frames[1], &frames[2]));
    motion_prepare(frames);
#else
    ESP_ERROR_CHECK(esp_lcd_dpi_panel_get_frame_buffer(panel, 1, &frames[0]));
    draw_cross(frames[0]);
#endif
    ESP_ERROR_CHECK(esp_cache_msync(frames[0], WIDTH * HEIGHT * 3, ESP_CACHE_MSYNC_FLAG_DIR_C2M));
    const esp_lcd_dpi_panel_event_callbacks_t events = {
#if ESP_IDF_VERSION >= ESP_IDF_VERSION_VAL(6, 1, 0)
        .on_frame_buf_complete = count_refresh,
#if WS35H_INTERACTIVE
        .on_vsync = count_vsync,
#endif
#else
        .on_refresh_done = count_refresh,
#endif
    };
    display->task = WS35H_INTERACTIVE ? xTaskGetCurrentTaskHandle() : NULL;
    ESP_ERROR_CHECK(esp_lcd_dpi_panel_register_event_callbacks(panel, &events, display));
}

void display_start(display_t *display)
{
    display_create_bus(display, true);
    display_prepare(display);
    ESP_ERROR_CHECK(esp_lcd_panel_init(display->panel));
#if ESP_IDF_VERSION < ESP_IDF_VERSION_VAL(6, 1, 0)
    // 5.5.4 switches to automatic clock control in esp_lcd_panel_init().
    mipi_dsi_host_ll_set_clock_lane_state(MIPI_DSI_LL_GET_HOST(0), MIPI_DSI_LL_CLOCK_LANE_STATE_HS);
#endif
    display_log_config();
}

void display_log_config(void)
{
    dsi_host_dev_t *host = MIPI_DSI_LL_GET_HOST(0);
    ESP_LOGI(TAG, "DSI readback: mode=%u LP HFP/HBP=%u/%u TX EoTp=%u ACK=%u auto_clk=%u",
             (unsigned)host->vid_mode_cfg.vid_mode_type,
             (unsigned)host->vid_mode_cfg.lp_hfp_en, (unsigned)host->vid_mode_cfg.lp_hbp_en,
             (unsigned)host->pckhdl_cfg.eotp_tx_en, (unsigned)host->vid_mode_cfg.frame_bta_ack_en,
             (unsigned)host->lpclk_ctrl.auto_clklane_ctrl);
    ESP_LOGI(TAG, "LP VSA/VBP/VFP/VACT=%u/%u/%u/%u",
             (unsigned)host->vid_mode_cfg.lp_vsa_en, (unsigned)host->vid_mode_cfg.lp_vbp_en,
             (unsigned)host->vid_mode_cfg.lp_vfp_en, (unsigned)host->vid_mode_cfg.lp_vact_en);
}
