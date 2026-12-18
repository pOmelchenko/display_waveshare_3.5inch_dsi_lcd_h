#include <string.h>
#include "driver/i2c_master.h"
#include "esp_log.h"
#include "touch.h"

static const char *const TAG = "touch";
static i2c_master_dev_handle_t gt;

static esp_err_t read_block(uint16_t reg, uint8_t *buf, size_t count)
{
    const uint8_t address[] = {reg >> 8, reg & 0xff};
    return i2c_master_transmit_receive(gt, address, sizeof(address), buf, count, 25);
}

bool touch_init(void)
{
    // Rev1.2 J3 shares I2C with the codec. No touch INT or RESET pins.
    const i2c_master_bus_config_t pins = {
        .i2c_port = 0, .sda_io_num = 7, .scl_io_num = 8,
        .clk_source = I2C_CLK_SRC_DEFAULT, .glitch_ignore_cnt = 7,
    };
    i2c_master_bus_handle_t bus;
    if (i2c_new_master_bus(&pins, &bus) != ESP_OK) {
        return false;
    }
#if WS35H_EXPERIMENT
    const uint8_t probes[] = {0x2c, 0x2d, 0x45};
    for (unsigned i = 0; i < sizeof(probes); i++) {
        esp_err_t result = i2c_master_probe(bus, probes[i], 30);
        ESP_LOGI(TAG, "address 0x%02x %s", probes[i], esp_err_to_name(result));
    }
#endif
    const uint8_t addresses[] = {0x5d, 0x14};
    for (unsigned i = 0; i < sizeof(addresses); i++) {
        const i2c_device_config_t dev = {
            .dev_addr_length = I2C_ADDR_BIT_LEN_7,
            .device_address = addresses[i], .scl_speed_hz = 400000,
        };
        if (i2c_master_probe(bus, addresses[i], 30) != ESP_OK ||
            i2c_master_bus_add_device(bus, &dev, &gt) != ESP_OK) {
            continue;
        }
        uint8_t info[10];
        if (read_block(0x8140, info, sizeof(info)) == ESP_OK &&
            memcmp(info, "911", 3) == 0) {
            ESP_LOGI(TAG, "GT911 at 0x%02x, reported size %u x %u",
                     addresses[i], touch_le16(info + 6), touch_le16(info + 8));
            return true;
        }
        i2c_master_bus_rm_device(gt);
        gt = NULL;
    }
    i2c_del_master_bus(bus);
    return false;
}

void touch_poll(touch_state_t *state)
{
    // Read the ready flag and the first contact in one transaction.
    uint8_t data[REPORT_BYTES] = {0};
    const unsigned first = 1 + CONTACT_BYTES;
    if (read_block(0x814e, data, first) != ESP_OK) {
        state->io_errors++;
        return;
    }
    if (!(data[0] & 0x80)) {
        return;
    }
    unsigned count = data[0] & 0xf;
    if (count > 1 && count <= TOUCH_MAX &&
        read_block(0x814e + first, data + first, (count - 1) * CONTACT_BYTES) != ESP_OK) {
        state->io_errors++;
        return;
    }
    // Acknowledge only after all contact records have been read.
    const uint8_t ack[] = {0x81, 0x4e, 0};
    if (i2c_master_transmit(gt, ack, sizeof(ack), 25) != ESP_OK) {
        state->io_errors++;
        return;
    }
    touch_apply_report(state, data);
}
