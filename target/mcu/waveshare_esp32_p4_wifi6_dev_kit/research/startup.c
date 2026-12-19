#include "hal/mipi_dsi_host_ll.h"
#include "diag.h"
#include "display.h"
#include "experiment.h"

void app_main(void)
{
    static display_t display = { .on_vsync = experiment_vsync };
    diag_prepare();
    display_create_bus(&display, lab.mode != LP11);
    mipi_dsi_host_ll_enable_bta(MIPI_DSI_LL_GET_HOST(0), false);
    mipi_dsi_host_ll_enable_tx_eotp(MIPI_DSI_LL_GET_HOST(0), false, false);
    diag_after_phy();

    display_prepare(&display);
    ESP_ERROR_CHECK(phy_stop(lab.mode != LP11) ? ESP_OK : ESP_ERR_TIMEOUT);
    if (lab.mode == BASELINE) {
        pulse();
        ESP_ERROR_CHECK(esp_lcd_panel_init(display.panel));
    }
    display_log_config();
    experiment_run(display.panel, display.frames, &display.refreshes, &display.vsyncs);
}
