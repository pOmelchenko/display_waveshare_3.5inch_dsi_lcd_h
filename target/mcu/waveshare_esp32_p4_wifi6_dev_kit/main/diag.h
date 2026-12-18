#pragma once
#include <stdbool.h>
#include <stdint.h>

void diag_prepare(void);
void diag_after_phy(void);
bool diag_command(const char *line);
void diag_legacy_begin(const char *stage);
void diag_legacy_end(void);
bool poll_touch(void);
extern int64_t frame_end, video_started;
extern unsigned pattern;
extern bool capturing;

// Optional stage B output. No pin is assigned to this fixture by default.
void marker(bool level);
void pulse(void);
