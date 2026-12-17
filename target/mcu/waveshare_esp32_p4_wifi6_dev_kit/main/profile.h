#pragma once

// Each step changes one aspect of the link relative to the preceding step.
enum ws35h_profile {
    WS35H_BASELINE,
    WS35H_HORIZONTAL_LP,
    WS35H_BURST,
    WS35H_NO_EOTP,
    WS35H_CANDIDATE,
    WS35H_VIDEO_LP,
};

enum {
    HORIZONTAL_LP = WS35H_PROFILE >= WS35H_HORIZONTAL_LP,
    BURST = WS35H_PROFILE >= WS35H_BURST,
    TX_EOTP = WS35H_PROFILE < WS35H_NO_EOTP,
    NEW_TIMING = WS35H_PROFILE >= WS35H_CANDIDATE,
    VERTICAL_LP = WS35H_PROFILE == WS35H_VIDEO_LP,

    WIDTH = 480, HEIGHT = 800,
    DOT_CLOCK_HZ = NEW_TIMING ? 33150000 : 33600000,
    HFP = NEW_TIMING ? 20 : 48,
    HSA = NEW_TIMING ? 10 : 32,
    HBP = NEW_TIMING ? 140 : 80,
    VFP = NEW_TIMING ? 4 : 3,
    VSA = NEW_TIMING ? 4 : 10,
    VBP = NEW_TIMING ? 42 : 62,
};

_Static_assert(DOT_CLOCK_HZ == 60 * (WIDTH + HFP + HSA + HBP) * (HEIGHT + VFP + VSA + VBP),
               "Expected a nominal 60 Hz frame rate");
