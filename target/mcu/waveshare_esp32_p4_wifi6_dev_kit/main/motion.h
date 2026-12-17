#pragma once

#include <stdatomic.h>
#include "esp_lcd_panel_ops.h"

enum { MOTION_BUFFERS = 3 };
void motion_prepare(void **frames);
void motion_run(esp_lcd_panel_handle_t panel, void **frames,
                atomic_uint *refreshes, atomic_uint *vsyncs);
