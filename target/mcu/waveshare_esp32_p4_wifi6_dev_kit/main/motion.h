#pragma once

#include "touch.h"

enum { MOTION_BUFFERS = 3, MOTION_STEPS = 60 };
void motion_prepare(void **frames);
void motion_paint(uint8_t *fb, unsigned phase, unsigned fps, const touch_state_t *touch,
                  const touch_state_t *old, bool online);
void draw_cross(uint8_t *frame);
