#include <inttypes.h>
#include <stdio.h>
#include <string.h>
#include "trace.h"

unsigned icn_no_reply, icn_read_errors;
static sample_t images[2][MAX_REG + 1];
static unsigned sequence;
static const char *const result_name[] = {"--", "ok", "no-reply", "error"};

static void print_sample(sample_t s)
{
    if (s.result == VALID) {
        printf("%02x", s.value);
    } else {
        printf("%s", result_name[s.result]);
    }
}

void snapshot_diff(void)
{
    if (sequence < 2) {
        puts("Need two snapshots");
        return;
    }
    unsigned changes = 0;
    for (unsigned r = 0; r <= MAX_REG; ++r) {
        sample_t a = images[(sequence - 1) % 2][r], b = images[sequence % 2][r];
        if (a.result != b.result || (b.result == VALID && a.value != b.value)) {
            printf(" %02x=", r);
            print_sample(a);
            printf("->");
            print_sample(b);
            ++changes;
        }
    }
    printf(" changes=%u\n", changes);
}

void icn_capture(const char *stage, int64_t stamp)
{
    static const uint8_t ranges[][2] = {
        {0, 3}, {8, 0x14}, {0x20, 0x32}, {0x80, 0x81}, {0x86, 0x86}, {0x8a, 0x8a}
    };
    static const uint8_t id[] = {0xc1, 0x62, 0x11};
    sample_t *s = images[++sequence % 2];
    memset(s, 0, sizeof(images[0]));
    bool mismatch = false;
    unsigned last = 0;
    for (unsigned i = 0; i < sizeof(ranges) / sizeof(*ranges); i++) {
        for (unsigned r = ranges[i][0]; r <= ranges[i][1]; r++) {
            last = r;
            s[r] = icn_read_byte(r);
            mismatch = r < sizeof(id) && s[r].result == VALID && s[r].value != id[r];
            if (s[r].result != VALID || mismatch) {
                goto done;
            }
        }
    }
done:
    printf("t=%" PRId64 " snapshot=%u %s", stamp, sequence, stage);
    for (unsigned i = 0; i < sizeof(ranges) / sizeof(*ranges) && ranges[i][0] <= last; i++) {
        printf(" [%02x]", ranges[i][0]);
        for (unsigned r = ranges[i][0]; r <= ranges[i][1] && r <= last; r++) {
            printf(" ");
            print_sample(s[r]);
        }
    }
    if (s[last].result != VALID) {
        printf(" at=%02x", last);
    } else if (mismatch) {
        printf(" ID mismatch");
    }
    if (s[0x2a].result == VALID) {
        unsigned b = s[0x2a].value;
        printf(" 2a=%02x BIST_GEN=%u MODE=%u H/V/DE=%u/%u/%u", b,
               (b >> 3) & 1, b >> 4, (b >> 2) & 1, (b >> 1) & 1, b & 1);
    }
    puts("");
    if (sequence > 1) {
        snapshot_diff();
    }
}
