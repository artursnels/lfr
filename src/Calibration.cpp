#include "Calibration.h"
#include <Arduino.h>
#include <Preferences.h>


static const uint16_t MIN_SPAN = 600;


static const uint16_t GLITCH_LOW  = 30;
static const uint16_t GLITCH_HIGH = 4090;

Calibration::Calibration() : valid(false) {
    for (int i = 0; i < 8; i++) { lo[i] = 0; hi[i] = 4095; }
}

void Calibration::begin() {
    Preferences prefs;
    prefs.begin("calib", true);            // read-only
    valid = prefs.getBool("valid", false);
    if (valid) {
        for (int i = 0; i < 8; i++) {
            char k[8];
            snprintf(k, sizeof(k), "lo%d", i); lo[i] = prefs.getUShort(k, 0);
            snprintf(k, sizeof(k), "hi%d", i); hi[i] = prefs.getUShort(k, 4095);
        }
    }
    prefs.end();
}

void Calibration::save() {
    Preferences prefs;
    prefs.begin("calib", false);
    prefs.putBool("valid", true);
    for (int i = 0; i < 8; i++) {
        char k[8];
        snprintf(k, sizeof(k), "lo%d", i); prefs.putUShort(k, lo[i]);
        snprintf(k, sizeof(k), "hi%d", i); prefs.putUShort(k, hi[i]);
    }
    prefs.end();
    valid = true;
}

void Calibration::reset() {
    for (int i = 0; i < 8; i++) {
        lo[i] = 4095;   // will shrink toward the real floor
        hi[i] = 0;      // will grow toward the real line
    }
    valid = false;
}

void Calibration::observe(const uint16_t* raw) {
    for (int i = 0; i < 8; i++) {
        uint16_t v = raw[i];

        // Reject glitch/dropout samples. A genuine reflectance reading is never
        // exactly 0 or exactly 4095 — those are ADC saturation, an I2C hiccup,
        // or motor-noise artifacts during the sweep. Latching one as the min/max
        // poisons the whole calibration (a single 0 makes lo=0 forever, which
        // disables floor subtraction entirely). Skip them.
        if (v <= GLITCH_LOW || v >= GLITCH_HIGH) continue;

        if (v < lo[i]) lo[i] = v;
        if (v > hi[i]) hi[i] = v;
    }
}

uint16_t Calibration::normalize(int ch, uint16_t raw) const {
    if (!valid) {
        // No calibration: passthrough scaled to 0..1000 of full range.
        return (uint16_t)((uint32_t)raw * 1000 / 4095);
    }
    int span = (int)hi[ch] - (int)lo[ch];
    if (span < MIN_SPAN) {
        // This channel never saw a clear line during the sweep — don't trust
        // it. Scale against full range so it can't dominate the average.
        return (uint16_t)((uint32_t)raw * 1000 / 4095);
    }
    int v = ((int)raw - (int)lo[ch]) * 1000 / span;
    if (v < 0)    v = 0;
    if (v > 1000) v = 1000;
    return (uint16_t)v;
}
