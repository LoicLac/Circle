#pragma once

// An immutable snapshot of all 16 control parameter targets.
// This is created in the main loop and read by the audio thread.
struct ParameterSnapshot {
    float p[16];
};
