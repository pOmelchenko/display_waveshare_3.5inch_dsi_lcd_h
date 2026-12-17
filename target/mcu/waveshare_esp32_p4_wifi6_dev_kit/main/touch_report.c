#include "profile.h"
#include "touch.h"

void touch_apply_report(touch_state_t *state, const uint8_t data[REPORT_BYTES])
{
    if (!(data[0] & 0x80)) {
        return;
    }
    unsigned count = data[0] & 0xf;
    if (count > TOUCH_MAX) {
        state->invalid++;
        return;
    }

    // Only publish complete, consistent reports. Contact order can change.
    touch_state_t next = *state;
    unsigned previous_ids = 0, ids = 0;
    for (unsigned i = 0; i < state->count; i++) {
        previous_ids |= 1U << state->contacts[i].id;
    }
    for (unsigned i = 0; i < count; i++) {
        const uint8_t *p = data + 1 + CONTACT_BYTES * i;
        unsigned id = p[0] & 0xf;
        unsigned x = touch_le16(p + 1), y = touch_le16(p + 3);
        if ((ids & (1U << id)) || x > WIDTH || y > HEIGHT) {
            state->invalid++;
            return;
        }
        ids |= 1U << id;
        // The observed 481 x 801 range includes the right and bottom endpoints.
        next.edges += x == WIDTH || y == HEIGHT;
        next.contacts[i] = (contact_t){id, x == WIDTH ? WIDTH - 1 : x,
                                          y == HEIGHT ? HEIGHT - 1 : y};
        if ((x < 96 || x >= WIDTH - 96) && (y < 96 || y >= HEIGHT - 96)) {
            next.corners |= 1U << ((y >= HEIGHT / 2) * 2 + (x >= WIDTH / 2));
        }
    }
    next.presses += __builtin_popcount(ids & ~previous_ids);
    next.releases += __builtin_popcount(previous_ids & ~ids);
    next.count = count;
    if (count > next.peak) {
        next.peak = count;
    }
    *state = next;
}
