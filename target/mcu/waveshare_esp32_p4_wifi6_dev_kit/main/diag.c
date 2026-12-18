#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "esp_heap_caps.h"
#include "esp_timer.h"
#include "esp_system.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "hal/mipi_dsi_host_ll.h"
#include "diag.h"
#include "experiment.h"
#include "trace.h"

// Define only after checking the exact board revision and attached peripherals.
#ifdef WS35H_VERIFIED_MARKER_GPIO
#include "driver/gpio.h"
#endif
void marker(bool level)
{
#ifdef WS35H_VERIFIED_MARKER_GPIO
    gpio_set_level(WS35H_VERIFIED_MARKER_GPIO, level);
#else
    (void)level;
#endif
}

void pulse(void)
{
    marker(true);
    marker(false);
}

#define CAPACITY 180000
static trace_t logbook;
static char profile[16] = "passive";
static unsigned period = 10000, delay_ms = WS35H_DELAY_MS;
static bool reverse, guards = true;
static int64_t phy_at;
bool capturing;

static const char *const modes[] = {"video", "black", "video_stop", "lp11", "ulps", "phy_off"};
static const char *const colors[] = {"cross", "red", "green", "blue", "white", "black"};
static struct {
    int64_t origin, end, frame;
    unsigned width, interval, mode, color, phy;
    bool reverse, guards;
    char name[24];
} meta;

static bool select_profile(const char *arg)
{
    uint8_t plan[MAX_PLAN];
    if (make_plan(arg, false, false, plan) > MAX_PLAN) {
        return false;
    }
    strcpy(profile, arg);
    lab.snapshots = false;
    return true;
}

static void clear(void)
{
    logbook = (trace_t){.data = logbook.data, .capacity = CAPACITY};
    memset(&meta, 0, sizeof(meta));
}

static void begin(const char *name, int64_t origin, unsigned mode)
{
    clear();
    meta.origin = origin;
    meta.mode = mode;
    meta.frame = frame_end;
    meta.color = pattern;
    meta.phy = MIPI_DSI_LL_GET_HOST(0)->phy_status.val;
    strlcpy(meta.name, name, sizeof(meta.name));
}

void diag_legacy_begin(const char *stage)
{
    begin(stage, esp_timer_get_time(),
          MIPI_DSI_LL_GET_HOST(0)->lpclk_ctrl.phy_txrequestclkhs ? VIDEO_STOP : LP11);
    reserve_group(&logbook, 41);
}

sample_t legacy_attempt(unsigned reg)
{
    reading_t *row = &logbook.data[logbook.count++];
    row->group = 1;
    return icn_attempt(reg, row, meta.origin);
}

void diag_legacy_end(void)
{
    finish_group(&logbook, 0, false);
    meta.end = meta.origin + logbook.data[logbook.count - 1].end;
    meta.width = logbook.count;
}

static void summary(void)
{
    printf("TRACE profile=%s mode=%s color=%s order=%s guards=%u interval=%u width=%u "
           "origin=%lld end=%lld frame=%lld phy_at=%lld phy=%x groups=%u rows=%u "
           "missed=%u overflow=%u cancelled=%u errors=%u absent=%u inconsistent=%u\n",
           meta.name[0] ? meta.name : "empty", modes[meta.mode], colors[meta.color],
           meta.reverse ? "reverse" : "forward", meta.guards, meta.interval, meta.width,
           meta.origin, meta.end, meta.frame, phy_at, meta.phy, logbook.groups, logbook.count,
           logbook.missed, logbook.overflow, logbook.cancelled, logbook.errors,
           logbook.absent, logbook.inconsistent);
}

static void output(bool changes)
{
    summary();
    sample_t last[MAX_REG + 1] = {0};
    for (unsigned i = 0; i < logbook.count; i++) {
        const reading_t *r = &logbook.data[i];
        sample_t *prev = &last[r->reg];
        if (!changes || prev->result != r->result || prev->value != r->value) {
            printf("R %x %x %x %x %x %x %x %x %x %x\n", (unsigned)r->group,
                   (unsigned)r->begin, (unsigned)r->end, r->reg, r->result, r->value,
                   (unsigned)r->st0, (unsigned)r->st1, (unsigned)r->phy, r->contacts);
        }
        *prev = (sample_t){r->value, r->result};
        if (!(i % 32)) {
            poll_touch();
            vTaskDelay(1);
        }
    }
}

// Only cancellation is accepted during acquisition. Never dispatch nested commands.
static bool stop_requested(void)
{
    static char line[16];
    static unsigned used;
    char ch;
    for (unsigned i = 0; i < 32 && read(STDIN_FILENO, &ch, 1) == 1; i++) {
        if (ch == '\r' || ch == '\n') {
            line[used] = 0;
            used = 0;
            if (!strcmp(line, "diag stop") || !strcmp(line, "stop")) {
                return true;
            }
        } else if (used < sizeof(line) - 1) {
            line[used++] = ch;
        }
    }
    return false;
}

// A zero duration requests one group at the delay. Otherwise skip late slots,
// retaining their count. A loss run is referenced to the final VSYNC ISR.
static bool acquire(int64_t origin, unsigned duration, unsigned delay, bool once, unsigned mode)
{
    uint8_t plan[MAX_PLAN];
    unsigned width = make_plan(profile, reverse, guards, plan);
    if (width > MAX_PLAN || (width && (mode != VIDEO_STOP && mode != LP11))) {
        return false;
    }
    begin(profile, origin, mode);
    meta.width = width;
    meta.reverse = reverse;
    meta.guards = guards;
    meta.interval = period;
    int64_t due = origin + delay * 1000LL, until = origin + duration * 1000LL;
    int64_t touch = origin + 10000, yield = origin + 30000;
    while (true) {
        int64_t now = esp_timer_get_time();
        if (stop_requested()) {
            logbook.cancelled = true;
            break;
        }
        if (duration && now >= until) {
            if (width && due < until) {
                logbook.missed += once || !period ? 1 : (until - due + period - 1) / period;
            }
            break;
        }
        if (now >= touch) {
            poll_touch();
            touch = now + 10000;
        }
        if (now >= yield) {
            vTaskDelay(1);
            yield = esp_timer_get_time() + 30000;
            continue;
        }
        if (now < due || !width) {
            if (!duration && !width) {
                break;
            }
            if ((!width || due - now > 12000) && (!duration || until - now > 12000)) {
                vTaskDelay(1);
            }
            continue;
        }
        if (!reserve_group(&logbook, width)) {
            break;
        }
        unsigned first = logbook.count;
        for (unsigned j = 0; j < width; j++) {
            if (stop_requested()) {
                logbook.cancelled = true;
                break;
            }
            now = esp_timer_get_time();
            if (duration && now >= until) {
                logbook.missed++;
                break;
            }
            if (now >= touch) {
                poll_touch();
                touch = now + 10000;
            }
            if (now >= yield) {
                vTaskDelay(1);
                yield = esp_timer_get_time() + 30000;
            }
            reading_t *r = &logbook.data[logbook.count++];
            r->group = logbook.groups;
            icn_attempt(plan[j], r, origin);
        }
        finish_group(&logbook, first, guards && logbook.count - first == width);
        if (!duration || logbook.cancelled) {
            break;
        }
        if (once) {
            due = until;
        } else if (period) {
            due += period;
            now = esp_timer_get_time();
            int64_t limit = now < until ? now : until;
            if (due < limit) {
                unsigned skipped = (limit - due + period - 1) / period;
                due += (int64_t)skipped * period;
                logbook.missed += skipped;
            }
        }
    }
    meta.end = esp_timer_get_time();
    return true;
}

void diag_prepare(void)
{
    logbook.data = heap_caps_malloc(CAPACITY * sizeof(reading_t), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    ESP_ERROR_CHECK(logbook.data ? ESP_OK : ESP_ERR_NO_MEM);
#ifdef WS35H_VERIFIED_MARKER_GPIO
    ESP_ERROR_CHECK(gpio_set_direction(WS35H_VERIFIED_MARKER_GPIO, GPIO_MODE_OUTPUT));
    marker(false);
#endif
    char line[64] = WS35H_BOOT;
    if (WS35H_BOOT_WINDOW_MS) {
        puts("BOOT mode profile delay_ms");
        int64_t deadline = esp_timer_get_time() + WS35H_BOOT_WINDOW_MS * 1000LL;
        unsigned n = 0;
        char c, arg[sizeof(line)];
        while (esp_timer_get_time() < deadline) {
            if (read(STDIN_FILENO, &c, 1) != 1) {
                vTaskDelay(1);
            } else if (c == '\n' || c == '\r') {
                if (n) {
                    arg[n] = 0;
                    strcpy(line, arg);
                    break;
                }
            } else if (n < sizeof(arg) - 1) {
                arg[n++] = c;
            }
        }
    }
    char mode[16], name[16], extra;
    unsigned delay;
    int fields = sscanf(line, "%15s %15s %u %c", mode, name, &delay, &extra);
    if ((fields == 2 || (fields == 3 && delay <= 60000)) &&
        (!strcmp(mode, "video") || !strcmp(mode, "lp11") || !strcmp(mode, "video_stop")) &&
        select_profile(name)) {
        lab.mode = !strcmp(mode, "video") ? BASELINE : !strcmp(mode, "lp11") ? LP11 : VIDEO_STOP;
        if (fields == 3) {
            delay_ms = delay;
        }
    } else {
        puts("REJECTED boot selection");
    }
}

void diag_after_phy(void)
{
    phy_at = esp_timer_get_time();
    ESP_ERROR_CHECK(phy_stop(lab.mode != LP11) ? ESP_OK : ESP_ERR_TIMEOUT);
    if (strcmp(profile, "passive")) {
        acquire(phy_at, 0, delay_ms, true, lab.mode == LP11 ? LP11 : VIDEO_STOP);
        summary();
    }
    printf("START %s %s %u phy_at=%lld idf=%s\n", modes[lab.mode], profile, delay_ms,
           phy_at, esp_get_idf_version());
}

static bool loss(const char *name, unsigned duration, unsigned delay, bool once)
{
    unsigned m = BLACK;
    while (m <= PHY_OFF && strcmp(name, modes[m])) {
        m++;
    }
    if (!duration || m > PHY_OFF || lab.mode != BASELINE || lab.remaining || lab.snapshots ||
        (m != LP11 && m != VIDEO_STOP && strcmp(profile, "passive")) ||
        (m == ULPS && lab.touch_wake) || delay >= duration) {
        return false;
    }
    capturing = true;
    enter_mode(m);
    capturing = false;
    if (lab.mode != m) {
        return false;
    }
    bool ok = acquire(m == BLACK ? lab.entered : frame_end, duration, delay, once, m);
    wake();
    summary();
    return ok && lab.mode == BASELINE;
}

bool diag_command(const char *cmd)
{
    unsigned ms = 0, delay = 0;
    char name[16], extra;
    if (!strncmp(cmd, "profile ", 8)) {
        return select_profile(cmd + 8);
    }
    if (!strcmp(cmd, "order forward") || !strcmp(cmd, "order reverse")) {
        reverse = !strcmp(cmd, "order reverse");
    } else if (!strcmp(cmd, "guards on") || !strcmp(cmd, "guards off")) {
        guards = !strcmp(cmd, "guards on");
    } else if (sscanf(cmd, "interval %u %c", &ms, &extra) == 1 && ms <= 300000000) {
        period = ms;
    } else if (!strncmp(cmd, "frame ", 6)) {
        for (unsigned i = 0; i < sizeof(colors) / sizeof(*colors); i++) {
            if (!strcmp(cmd + 6, colors[i])) {
                pattern = i;
                return true;
            }
        }
        return false;
    } else if (!strcmp(cmd, "clear")) {
        clear();
    } else if (!strcmp(cmd, "summary") || !strcmp(cmd, "status")) {
        printf("selected=%s interval_us=%u reverse=%u guards=%u\n", profile, period, reverse, guards);
        summary();
    } else if (!strcmp(cmd, "export") || !strcmp(cmd, "changes")) {
        output(!strcmp(cmd, "changes"));
    } else if (!strncmp(cmd, "loss ", 5)) {
        int n = sscanf(cmd + 5, "%15s %u %u %c", name, &ms, &delay, &extra);
        return (n == 2 || n == 3) && ms <= 300000 && loss(name, ms, delay, n == 3);
    } else if (!strcmp(cmd, "help")) {
        puts("diag profile passive|identity|bist|geometry|reset|combined|full\n"
             "diag order forward|reverse / guards on|off / interval US / sample [DELAY_MS]\n"
             "diag frame cross|red|green|blue|white|black / loss MODE MS [ONE_AT_MS]\n"
             "diag trace MS / stop / status / changes / summary / export / clear");
    } else {
        bool single = !strcmp(cmd, "sample") || sscanf(cmd, "sample %u %c", &delay, &extra) == 1;
        if ((!single && (sscanf(cmd, "trace %u %c", &ms, &extra) != 1 || !ms)) ||
            ms > 300000 || delay > 300000 || lab.remaining ||
            (lab.mode != LP11 && lab.mode != VIDEO_STOP) ||
            !acquire(esp_timer_get_time(), ms, delay, single, lab.mode)) {
            return false;
        }
        summary();
    }
    return true;
}
