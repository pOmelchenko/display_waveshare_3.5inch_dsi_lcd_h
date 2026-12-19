#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "esp_timer.h"
#include "experiment.h"
#include "icn6211.h"
#include "diag.h"

static bool number(const char *arg, unsigned *out)
{
    if (*arg < '0' || *arg > '9') {
        return false;
    }
    char *end;
    unsigned long value = strtoul(arg, &end, 10);
    if (*end || value > 86400) {
        return false;
    }
    *out = value;
    return true;
}

static void execute(const char *cmd)
{
    unsigned n;
    lab.activity = esp_timer_get_time();
    if (!strncmp(cmd, "diag ", 5)) {
        if (!diag_command(cmd + 5)) {
            puts("REJECTED");
        }
    } else if (!strcmp(cmd, "status") || !strcmp(cmd, "stats") || !strcmp(cmd, "touch status")) {
        status();
    } else if (!strcmp(cmd, "wake") || !strcmp(cmd, "video start")) {
        lab.remaining = 0;
        wake();
    } else if (!strcmp(cmd, "diff")) {
        snapshot_diff();
    } else if (!strcmp(cmd, "probe") || !strcmp(cmd, "dump")) {
        if (lab.mode == VIDEO_STOP || lab.mode == LP11) {
            snapshot("manual");
        } else {
            puts("Need video stop or sleep lp11");
        }
    } else if (!strcmp(cmd, "snapshots on") || !strcmp(cmd, "snapshots off")) {
        lab.snapshots = !strcmp(cmd, "snapshots on");
        status();
    } else if (!strcmp(cmd, "touch wake off")) {
        lab.touch_wake = false;
        status();
    } else if (!strcmp(cmd, "touch wake on") && lab.online) {
        lab.touch_wake = true;
        status();
    } else if (!strncmp(cmd, "autosleep ", 10) && number(cmd + 10, &n)) {
        lab.idle_s = n;
        status();
    } else if (!strcmp(cmd, "video stop") || !strcmp(cmd, "sleep video_stop")) {
        enter_mode(VIDEO_STOP);
    } else if (!strcmp(cmd, "sleep lp11")) {
        enter_mode(LP11);
    } else if (!strcmp(cmd, "sleep phy_off")) {
        enter_mode(PHY_OFF);
    } else if (!strcmp(cmd, "sleep ulps")) {
        enter_mode(ULPS);
    } else if (!strcmp(cmd, "sleep touch_wake") && lab.online) {
        lab.touch_wake = true;
        enter_mode(ULPS);
    } else if (!strcmp(cmd, "black")) {
        enter_mode(BLACK);
    } else if (!strcmp(cmd, "baseline")) {
        enter_mode(BASELINE);
    } else if (!strncmp(cmd, "cycle ulps ", 11) && number(cmd + 11, &n) && n &&
               lab.mode == BASELINE && !lab.remaining) {
        lab.remaining = n;
    } else {
        puts("diag help | help | status | stats | probe | dump | diff | snapshots on/off | baseline | black\n"
             "video start/stop | sleep lp11/ulps/phy_off/touch_wake | wake | touch status\n"
             "touch wake on/off | autosleep SECONDS | cycle ulps COUNT");
    }
}

void command_poll(void)
{
    static char line[64];
    static unsigned used;
    char c;
    // The default IDF console VFS is non-blocking. Limit work per display tick.
    for (unsigned i = 0; i < sizeof(line) && read(STDIN_FILENO, &c, 1) == 1; i++) {
        if (c == '\r' || c == '\n') {
            if (used && used < sizeof(line)) {
                line[used] = 0;
                execute(line);
                printf("DONE %s\n", line);
            }
            used = 0;
            break;
        }
        if (c >= 32 && c <= 126 && used < sizeof(line)) {
            line[used++] = c;
        }
    }
}
