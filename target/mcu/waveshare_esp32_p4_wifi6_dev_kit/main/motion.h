#pragma once

#include <stdatomic.h>
#include "esp_lcd_panel_ops.h"
#include "touch.h"

enum { MOTION_BUFFERS = 3 };
void motion_prepare(void **frames);
void motion_run(esp_lcd_panel_handle_t panel, void **frames,
                atomic_uint *refreshes, atomic_uint *vsyncs);

void motion_paint(uint8_t *fb, unsigned phase, unsigned fps, const touch_state_t *touch,
                  const touch_state_t *old, bool online);
void draw_cross(uint8_t *frame);
