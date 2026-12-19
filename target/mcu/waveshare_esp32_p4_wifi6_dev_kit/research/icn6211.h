#pragma once

#include <stdint.h>

enum { UNREAD, VALID, NO_REPLY, ERROR };
typedef struct {
    uint8_t value, result;
} sample_t;

sample_t icn_read_byte(unsigned reg);
extern unsigned icn_no_reply, icn_read_errors;
void icn_capture(const char *stage, int64_t stamp);
void snapshot_diff(void);
