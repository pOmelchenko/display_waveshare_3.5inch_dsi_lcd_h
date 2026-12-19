#pragma once

#include <stdbool.h>
#include <stddef.h>
#include "icn6211.h"

enum { MAX_REG = 0xb8, MAX_PLAN = MAX_REG + 3 };
typedef struct {
    uint32_t begin, end, st0, st1, phy;
    uint32_t group;
    uint8_t reg, value, result, contacts; // 255 before GT911 discovery or offline
} reading_t;

typedef struct {
    reading_t *data;
    unsigned capacity, count, groups, missed, errors, absent, inconsistent;
    bool cancelled, overflow;
} trace_t;

sample_t icn_attempt(unsigned reg, reading_t *row, int64_t origin);
sample_t legacy_attempt(unsigned reg);
unsigned make_plan(const char *profile, bool reverse, bool check, uint8_t *plan);
bool reserve_group(trace_t *t, unsigned length);
void finish_group(trace_t *t, unsigned first, bool check);
