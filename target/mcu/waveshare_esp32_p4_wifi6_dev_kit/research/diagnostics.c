#include <inttypes.h>
#include <stdio.h>
#include "esp_heap_caps.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_timer.h"
#include "experiment.h"
#include "icn6211.h"

void status(void)
{
    static const char *const names[] = {"baseline", "black", "video_stop", "lp11", "ulps",
                                        "phy_off", "fault"};
    dsi_errors();
    printf("t=%" PRId64 " state=%s entered=%" PRId64 " entry_us=%" PRId64
           " touch_at=%" PRId64 " wake_us=%" PRId64 " ok=%u fail=%u left=%u resets=%u\n",
           esp_timer_get_time(), names[lab.mode], lab.entered, lab.entry_us, lab.touch_at,
           lab.wake_us, lab.passed, lab.failed, lab.remaining, lab.resets);
    phy_stats();
    video_stats();
    printf("GT911=%u polls=%u contacts=%u down/up=%u/%u io=%u invalid=%u touch_wake=%u idle_s=%u\n",
           lab.online, lab.polls, lab.touch.count, lab.touch.presses, lab.touch.releases,
           lab.touch.io_errors, lab.touch.invalid, lab.touch_wake, lab.idle_s);
    printf("dsi_errors=%u masks=%x/%x no_reply=%u read_errors=%u snapshots=%u "
           "heap=%u min=%u largest=%u stack_min=%u\n", lab.dsi_errors, lab.st0, lab.st1, icn_no_reply,
           icn_read_errors, lab.snapshots, (unsigned)heap_caps_get_free_size(MALLOC_CAP_8BIT),
           (unsigned)heap_caps_get_minimum_free_size(MALLOC_CAP_8BIT),
           (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_8BIT),
           (unsigned)uxTaskGetStackHighWaterMark(NULL));
}
