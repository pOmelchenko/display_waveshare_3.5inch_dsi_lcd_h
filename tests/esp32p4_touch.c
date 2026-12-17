#include <assert.h>
#include "touch.h"

int main(void)
{
    touch_state_t state = {0};
    uint8_t five[REPORT_BYTES] = {
        0x85,
        2, 0, 0, 0, 0, 1, 0, 0,
        3, 0xe0, 1, 0, 0, 1, 0, 0,
        0, 0, 0, 0x20, 3, 2, 0, 0,
        4, 0xe0, 1, 0x20, 3, 2, 0, 0,
        1, 240, 0, 144, 1, 2, 0, 0
    };
    touch_apply_report(&state, five);
    assert(state.count == 5 && state.peak == 5 && state.presses == 5);
    assert(state.edges == 3 && state.corners == 15);
    assert(state.contacts[3].x == 479 && state.contacts[3].y == 799);
    assert(state.contacts[4].x == 240 && state.contacts[4].y == 400);
    five[0] = 0;
    touch_apply_report(&state, five);
    assert(state.count == 5 && state.releases == 0);

    // Reordered IDs, then one new contact replacing a previous one.
    uint8_t two[REPORT_BYTES] = {0x82, 4, 1, 0, 2, 0, 1, 0, 0, 2, 5, 0, 6, 0};
    touch_apply_report(&state, two);
    assert(state.presses == 5 && state.releases == 3 && state.count == 2);
    two[1] = 3;
    touch_apply_report(&state, two);
    assert(state.presses == 6 && state.releases == 4 && state.contacts[0].id == 3);

    // Reject duplicate IDs, out-of-bounds coordinates and excessive counts atomically.
    two[1] = 2;
    touch_apply_report(&state, two);
    two[1] = 0;
    two[3] = 2;
    touch_apply_report(&state, two);
    two[0] = 0x86;
    touch_apply_report(&state, two);
    assert(state.invalid == 3 && state.count == 2 && state.contacts[0].id == 3);
    two[0] = 0x80;
    touch_apply_report(&state, two);
    touch_apply_report(&state, two);
    assert(state.releases == 6 && state.count == 0 && state.peak == 5);
    return 0;
}
