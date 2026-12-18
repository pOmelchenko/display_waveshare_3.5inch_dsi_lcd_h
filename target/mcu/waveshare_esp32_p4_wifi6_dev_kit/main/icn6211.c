#include <stdio.h>
#include "esp_timer.h"
#include "hal/mipi_dsi_host_ll.h"
#include "experiment.h"
#include "diag.h"
#include "trace.h"

static unsigned mask0, mask1;

#define HOST MIPI_DSI_LL_GET_HOST(0)

static unsigned sample_errors(void)
{
    // Count nonzero samples and retain both masks, including timeout evidence.
    unsigned a = HOST->int_st0.val, b = HOST->int_st1.val;
    mask0 |= a;
    mask1 |= b;
    lab.st0 |= a;
    lab.st1 |= b;
    lab.dsi_errors += !!(a || b);
    return b | (a ? 1U << 31 : 0);
}

void dsi_errors(void)
{
    sample_errors();
}

static bool wait_fifo(bool response, int64_t end)
{
    do {
        dsi_host_cmd_pkt_status_reg_t s = HOST->cmd_pkt_status;
        if (s.gen_cmd_empty && !s.gen_rd_cmd_busy && (!response || !s.gen_pld_r_empty)) {
            return true;
        }
    } while (esp_timer_get_time() < end);
    return false;
}

static sample_t transfer(unsigned reg)
{
    // No HAL send/read helpers. Even command FIFO admission has a deadline.
    int64_t end = esp_timer_get_time() + 12000;
    if (!phy_can_read() || !wait_fifo(false, end) || !HOST->cmd_pkt_status.gen_pld_r_empty) {
        return (sample_t){.result = ERROR};
    }
    dsi_errors();
    uint32_t saved = HOST->cmd_mode_cfg.val;
    HOST->cmd_mode_cfg.ack_rqst_en = 0;
    HOST->cmd_mode_cfg.gen_sr_2p_tx = 1;
    HOST->cmd_mode_cfg.max_rd_pkt_size = 1;
    mipi_dsi_host_ll_gen_set_rx_vcid(HOST, 0);
    mipi_dsi_host_ll_gen_set_packet_header(HOST, 0, MIPI_DSI_DT_SET_MAXIMUM_RETURN_PKT, 0, 1);
    if (!wait_fifo(false, end)) {
        HOST->cmd_mode_cfg.val = saved;
        return (sample_t){.result = ERROR};
    }
    mipi_dsi_host_ll_enable_bta(HOST, true);
    mipi_dsi_host_ll_gen_set_packet_header(HOST, 0, MIPI_DSI_DT_GENERIC_READ_REQUEST_2, 1, reg);
    bool received = wait_fifo(true, end);
    uint8_t value = received ? (uint8_t)mipi_dsi_host_ll_gen_read_payload_fifo(HOST) : 0;
    mipi_dsi_host_ll_enable_bta(HOST, false);
    HOST->cmd_mode_cfg.val = saved;
    unsigned errors = sample_errors();
    // A standalone TO_LP_RX (INT_ST1 bit 1) with no payload is no reply.
    if (!received && errors == (1U << 1)) {
        return (sample_t){.result = NO_REPLY};
    }
    if (errors || !HOST->cmd_pkt_status.gen_pld_r_empty || HOST->cmd_pkt_status.gen_rd_cmd_busy) {
        return (sample_t){.result = ERROR};
    }
    return (sample_t){.value = value, .result = received ? VALID : NO_REPLY};
}

sample_t icn_attempt(unsigned reg, reading_t *row, int64_t origin)
{
    mask0 = mask1 = 0;
    marker(true);
    row->begin = esp_timer_get_time() - origin;
    sample_t byte = transfer(reg);
    row->end = esp_timer_get_time() - origin;
    marker(false);
    row->reg = reg;
    row->result = byte.result;
    row->value = byte.value;
    row->st0 = mask0;
    row->st1 = mask1;
    row->phy = HOST->phy_status.val;
    row->contacts = lab.online ? lab.touch.count : 255;
    icn_no_reply += byte.result == NO_REPLY;
    icn_read_errors += byte.result == ERROR;
    return byte;
}

sample_t icn_read_byte(unsigned reg)
{
    sample_t byte = legacy_attempt(reg);
    if (reg == 0 && byte.result != VALID && phy_can_read()) {
        byte = legacy_attempt(reg);
    }
    return byte;
}

void snapshot(const char *stage)
{
    if (!phy_can_read()) {
        printf("%s read unavailable (need idle command mode)\n", stage);
        return;
    }
    diag_legacy_begin(stage);
    icn_capture(stage, esp_timer_get_time());
    diag_legacy_end();
}
