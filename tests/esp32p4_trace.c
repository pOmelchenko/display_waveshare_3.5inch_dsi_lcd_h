#include <assert.h>
#include "trace.h"

int main(void)
{
    uint8_t plan[MAX_PLAN];
    assert(!make_plan("passive", false, true, plan));
    assert(make_plan("bad", true, false, plan) > MAX_PLAN);
    unsigned n = make_plan("full", true, true, plan);
    assert(n < MAX_PLAN && plan[0] == 0xb8 && plan[n - 3] == 0);
    assert(plan[n - 2] == 0xb8 && plan[n - 1] == 0);
    for (unsigned i = 1; i < n - 2; i++) {
        assert(plan[i] < plan[i - 1] && plan[i] != 0x7f);
    }
    assert(make_plan("geometry", false, true, plan) == 7);
    assert(plan[5] == 9 && plan[6] == 0x86);
    reading_t rows[] = {{.result = VALID}, {.result = NO_REPLY}, {.result = ERROR},
                        {.result = VALID}, {.result = VALID, .value = 1}, {.result = VALID}};
    trace_t trace = {.capacity = 6, .data = rows};
    assert(reserve_group(&trace, 6));
    trace.count = 6;
    finish_group(&trace, 0, true);
    assert(trace.errors == 1 && trace.absent == 1 && trace.inconsistent == 1);
    assert(!reserve_group(&trace, 1));
    assert(trace.overflow && trace.missed == 1 && trace.groups == 1);
    trace = (trace_t){.capacity = 6, .cancelled = true};
    assert(!reserve_group(&trace, 1) && !trace.overflow && !trace.groups);
}
