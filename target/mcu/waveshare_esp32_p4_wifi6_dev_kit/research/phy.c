#include <stdio.h>
#include "esp_rom_sys.h"
#include "esp_timer.h"
#include "hal/mipi_dsi_host_ll.h"
#include "hal/mipi_dsi_phy_ll.h"
#include "experiment.h"
#include "diag.h"

#define HOST MIPI_DSI_LL_GET_HOST(0)

static bool powered(void)
{
    return HOST->pwr_up.shutdownz && HOST->phy_rstz.phy_shutdownz &&
           HOST->phy_rstz.phy_rstz && HOST->phy_rstz.phy_enableclk;
}

bool phy_in_ulps(void)
{
    dsi_host_phy_status_reg_t s = HOST->phy_status;
    return powered() && !s.phy_ulpsactivenotclk && !s.phy_ulpsactivenot0lane;
}

bool phy_can_read(void)
{
    dsi_host_phy_status_reg_t s = HOST->phy_status;
    return powered() && s.phy_lock && s.phy_ulpsactivenotclk &&
           s.phy_ulpsactivenot0lane && s.phy_stopstate0lane && !s.phy_direction &&
           !HOST->phy_ulps_ctrl.val && HOST->mode_cfg.cmd_video_mode;
}

void phy_stats(void)
{
    dsi_host_phy_status_reg_t s = HOST->phy_status;
    printf("PHY power=%u rstz=%x lock=%u CLK/D0 stop=%u/%u activeNot=%u/%u "
           "ulps=%u ctrl=%x HSreq=%u dir=%u cmd=%u fifo=%x\n",
           powered(), (unsigned)HOST->phy_rstz.val, s.phy_lock, s.phy_stopstateclklane,
           s.phy_stopstate0lane, s.phy_ulpsactivenotclk, s.phy_ulpsactivenot0lane,
           phy_in_ulps(), (unsigned)HOST->phy_ulps_ctrl.val,
           HOST->lpclk_ctrl.phy_txrequestclkhs, s.phy_direction,
           HOST->mode_cfg.cmd_video_mode, (unsigned)HOST->cmd_pkt_status.val);
}

static bool wait_idle(bool hs)
{
    int64_t end = esp_timer_get_time() + 20000;
    do {
        if (phy_can_read() && HOST->phy_status.phy_stopstateclklane == !hs &&
            HOST->cmd_pkt_status.gen_cmd_empty && !HOST->cmd_pkt_status.gen_rd_cmd_busy) {
            return true;
        }
    } while (esp_timer_get_time() < end);
    return false;
}

bool phy_stop(bool hs)
{
    if (!powered() || HOST->phy_ulps_ctrl.val) {
        return false;
    }
    mipi_dsi_host_ll_set_clock_lane_state(HOST, hs ? MIPI_DSI_LL_CLOCK_LANE_STATE_HS
                                                   : MIPI_DSI_LL_CLOCK_LANE_STATE_LP);
    bool ok = wait_idle(hs);
    if (ok && !hs) {
        pulse();
    }
    return ok;
}

bool phy_ulps(void)
{
    if (!wait_idle(false)) {
        return false;
    }
    // Observe D0 entering Escape while the clock lane remains in Stop.
    HOST->phy_ulps_ctrl.phy_txrequlpslan = 1;
    int64_t end = esp_timer_get_time() + 20000;
    while (HOST->phy_status.phy_ulpsactivenot0lane) {
        if (esp_timer_get_time() >= end) {
            return false;
        }
    }
    HOST->phy_ulps_ctrl.phy_txrequlpsclk = 1;
    end = esp_timer_get_time() + 20000;
    do {
        if (phy_in_ulps()) {
            pulse();
            return true;
        }
    } while (esp_timer_get_time() < end);
    return false;
}

bool phy_off(void)
{
    if (!wait_idle(false)) {
        return false;
    }
    HOST->phy_rstz.val = 0;
    int64_t end = esp_timer_get_time() + 20000;
    do {
        if (!HOST->phy_rstz.val && !HOST->phy_status.phy_lock) {
            return true;
        }
    } while (esp_timer_get_time() < end);
    return false;
}

bool phy_wake(display_mode_t from)
{
    if (from == ULPS) {
        if (!phy_in_ulps()) {
            return false;
        }
        HOST->phy_ulps_ctrl.val = 0;
        esp_rom_delay_us(100);
        HOST->phy_ulps_ctrl.phy_txexitulpsclk = 1;
        esp_rom_delay_us(1500);
        unsigned clk = HOST->phy_status.val;
        HOST->phy_ulps_ctrl.phy_txexitulpslan = 1;
        esp_rom_delay_us(1500);
        unsigned active = HOST->phy_status.val;
        HOST->phy_ulps_ctrl.val = 0;
        esp_rom_delay_us(1100);
        if (!wait_idle(false)) {
            printf("Exit timeout status=%x/%x/%x, trying PHY reset\n", clk, active,
                   (unsigned)HOST->phy_status.val);
            lab.resets++;
            mipi_dsi_phy_ll_reset(HOST);
            esp_rom_delay_us(1500);
        }
    } else if (from == PHY_OFF) {
        mipi_dsi_phy_ll_power_on_off(HOST, true);
        mipi_dsi_phy_ll_reset(HOST);
        mipi_dsi_phy_ll_enable_clock_lane(HOST, true);
        mipi_dsi_phy_ll_force_pll(HOST, true);
    }
    bool ok = wait_idle(from == VIDEO_STOP);
    if (ok && from == ULPS) {
        pulse();
    }
    return ok;
}
