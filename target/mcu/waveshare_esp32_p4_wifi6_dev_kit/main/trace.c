#include <string.h>
#include "trace.h"

// Named configuration fields in chipone_dsi_readable_ranges. No debug/test ports.
static const uint8_t ranges[][2] = {
    {0, 3}, {8, 0x14}, {0x20, 0x37}, {0x48, 0x6b}, {0x79, 0x7d},
    {0x80, 0x81}, {0x86, 0x86}, {0x8a, 0x8a}, {0x8e, 0x8f},
    {0x95, 0x97}, {0xb0, MAX_REG}
};

unsigned make_plan(const char *profile, bool reverse, bool check, uint8_t *plan)
{
    static const uint8_t identity[] = {0, 1, 2, 3};
    static const uint8_t bist[] = {9, 0x14, 0x2a, 0x56};
    static const uint8_t geometry[] = {9, 0x20, 0x21, 0x22, 0x86};
    static const uint8_t reset[] = {9, 0x10, 0x11, 0x14, 0x37, 0x56, 0x7a, 0x86, 0x8a, 0xb7, 0xb8};
    static const uint8_t combined[] = {9, 0x14, 0x2a, 0x56, 0x20, 0x21, 0x22, 0x86};
    static const struct { const char *name; const uint8_t *regs; unsigned size; } profiles[] = {
        {"identity", identity, sizeof(identity)}, {"bist", bist, sizeof(bist)},
        {"geometry", geometry, sizeof(geometry)}, {"reset", reset, sizeof(reset)},
        {"combined", combined, sizeof(combined)}
    };
    unsigned n = 0;
    if (!strcmp(profile, "passive")) {
        return 0;
    }
    if (!strcmp(profile, "full")) {
        for (unsigned i = 0; i < sizeof(ranges) / sizeof(*ranges); i++) {
            for (unsigned r = ranges[i][0]; r <= ranges[i][1]; r++) {
                plan[n++] = r;
            }
        }
    } else {
        for (unsigned i = 0; i < sizeof(profiles) / sizeof(*profiles); i++) {
            if (!strcmp(profile, profiles[i].name)) {
                n = profiles[i].size;
                memcpy(plan, profiles[i].regs, n);
                break;
            }
        }
    }
    if (!n) {
        return MAX_PLAN + 1;
    }
    if (reverse) {
        for (unsigned i = 0; i < n / 2; i++) {
            uint8_t tmp = plan[i];
            plan[i] = plan[n - 1 - i];
            plan[n - 1 - i] = tmp;
        }
    }
    if (check) {
        plan[n] = plan[0];
        plan[n + 1] = plan[n - 1];
        n += 2;
    }
    return n;
}

bool reserve_group(trace_t *t, unsigned length)
{
    if (t->cancelled || t->overflow) {
        return false;
    }
    if (length > t->capacity - t->count) {
        t->overflow = true;
        t->missed++;
        return false;
    }
    t->groups++;
    return true;
}

void finish_group(trace_t *t, unsigned first, bool check)
{
    for (unsigned i = first; i < t->count; i++) {
        t->errors += t->data[i].result == ERROR;
        t->absent += t->data[i].result == NO_REPLY;
    }
    if (!check || t->count - first < 4) {
        return;
    }
    const reading_t *r = t->data;
    unsigned last = t->count - 1;
    unsigned a[] = {first, last - 2};
    for (unsigned i = 0; i < 2; i++) {
        reading_t x = r[a[i]], y = r[last - 1 + i];
        if (x.result == VALID && y.result == VALID && x.value != y.value) {
            t->inconsistent++;
            break;
        }
    }
}
