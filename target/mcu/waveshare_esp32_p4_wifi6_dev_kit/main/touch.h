#pragma once

#include <stdbool.h>
#include <stdint.h>

enum { TOUCH_MAX = 5, CONTACT_BYTES = 8, REPORT_BYTES = 1 + TOUCH_MAX * CONTACT_BYTES };

typedef struct {
    unsigned id, x, y;
} contact_t;

typedef struct {
    contact_t contacts[TOUCH_MAX];
    unsigned count, peak, presses, releases, corners;
    unsigned io_errors, invalid, edges;
} touch_state_t;

bool touch_init(void);
void touch_poll(touch_state_t *state);
void touch_apply_report(touch_state_t *state, const uint8_t data[REPORT_BYTES]);

static inline unsigned touch_le16(const uint8_t *p)
{
    return p[0] | ((unsigned)p[1] << 8);
}
