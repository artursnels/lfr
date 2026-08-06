#ifndef LINE_FOLLOWER_CALIBRATION_H
#define LINE_FOLLOWER_CALIBRATION_H
#include <cstdint>

// Per-sensor reflectance calibration.
//
// getSensor() returns an INVERTED reading: line (black tape) ≈ 3900, floor ≈
// low. But "low" and "high" differ per sensor and per floor — and on a dark
// cork floor the background can read ~2600 while tape reads ~3900, so a single
// global threshold can't separate them. This stores each channel's observed
// min (floor) and max (line) and normalizes every reading to 0..1000 against
// that channel's own range. After this, "on line" is relative to each sensor's
// real line level, and a dark-floor frame normalizes LOW instead of tripping a
// fixed threshold.
class Calibration {
public:
    uint16_t lo[8];   // per-channel floor level  (min seen during sweep)
    uint16_t hi[8];   // per-channel line level   (max seen during sweep)
    bool     valid;   // have we ever calibrated / loaded a calibration?

    Calibration();

    void begin();                       // load from NVS (sets valid)
    void save();                        // persist to NVS

    void reset();                       // start a fresh capture (lo=max, hi=min)
    void observe(const uint16_t* raw);  // fold one 8-sensor frame into lo/hi

    // Normalize one channel's raw reading to 0..1000 against its calibrated
    // range. Clamped. If uncalibrated, falls back to a passthrough scale.
    uint16_t normalize(int ch, uint16_t raw) const;
};

#endif //LINE_FOLLOWER_CALIBRATION_H