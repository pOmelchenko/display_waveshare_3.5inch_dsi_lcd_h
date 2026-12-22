#include <assert.h>
#include "icn6211.h"

static unsigned calls, trial;

sample_t icn_read_byte(unsigned reg)
{
    static const uint8_t id[] = {0xc1, 0x62, 0x11, 0xff};
    calls++;
    assert(reg <= 3 || (reg >= 8 && reg <= 0x14) || (reg >= 0x20 && reg <= 0x32) ||
           reg == 0x80 || reg == 0x81 || reg == 0x86 || reg == 0x8a);
    icn_no_reply += trial == 0;
    icn_read_errors += trial == 1;
    if (trial == 0) {
        return (sample_t){0, NO_REPLY};
    }
    if (trial == 1) {
        return (sample_t){0, ERROR};
    }
    if (trial == 2 && reg == 2) {
        return (sample_t){0, VALID};
    }
    uint8_t byte = reg < 4 ? id[reg] : reg == 0x2a ? (trial == 3 ? 1 : 0x49) : 0;
    return (sample_t){byte, VALID};
}

int main(void)
{
    const unsigned expected[] = {1, 1, 3, 40, 40, 40};
    for (trial = 0; trial < sizeof(expected) / sizeof(*expected); ++trial) {
        calls = 0;
        icn_capture("fake", trial);
        assert(calls == expected[trial]);
    }
    assert(icn_no_reply == 1 && icn_read_errors == 1);
    return 0;
}
