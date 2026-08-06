//
// Created by User on 17.03.2026.
//

#include "Debug.h"
#include <Arduino.h>

// ── Ring buffer storage (static members) ──
char Debug::_buf[Debug::LOG_LINES][Debug::LOG_LEN];
int  Debug::_head  = 0;
int  Debug::_count = 0;

Debug::Debug(Robot *robot) {
    this->robot = robot;
}

void Debug::pushLine(const char* s) {
    strncpy(_buf[_head], s, LOG_LEN - 1);
    _buf[_head][LOG_LEN - 1] = '\0';
    _head = (_head + 1) % LOG_LINES;
    if (_count < LOG_LINES) _count++;
}

void Debug::clearLog() {
    _head = 0;
    _count = 0;
}

// Dump oldest→newest as newline-separated text.
void Debug::dumpLog(String& out) {
    int start = (_count < LOG_LINES) ? 0 : _head;   // oldest slot
    for (int i = 0; i < _count; i++) {
        int idx = (start + i) % LOG_LINES;
        out += _buf[idx];
        out += '\n';
    }
}

/**
 * @brief Logger for line-follow debugging — mirrors to Serial AND a RAM ring
 *        buffer that the website's "see logs" button reads.
 *
 * Prints a throttled per-frame data line (~20 Hz so it doesn't choke the
 * control loop) AND an immediate marker whenever the lost/found state flips.
 *
 * Search for:
 *   LOST_BEGIN   → moment it lost the line (with its unique id)
 *   LOST_END     → moment it reacquired (same id)
 *   lost=1       → every frame where it was lost
 *   id=<n>       → all lines belonging to one specific loss event
 */
void Debug::logFrame(bool lost, uint32_t lostId) {
    unsigned long now = millis();
    char line[LOG_LEN];

    // ── State-change marker: always recorded, easy to ctrl+F ──
    if (!_started || lost != _lastLost) {
        if (lost) {
            snprintf(line, LOG_LEN, "*** LOST_BEGIN id=%lu t=%lums ***",
                     (unsigned long)lostId, now);
            Serial.println(line);
            pushLine(line);
        } else if (_started) {
            snprintf(line, LOG_LEN, "*** LOST_END   id=%lu t=%lums ***",
                     (unsigned long)lostId, now);
            Serial.println(line);
            pushLine(line);
        }
        _lastLost = lost;
        _started  = true;
    }

    // ── Throttled per-frame data ──
    if (now - _lastFrameMs < 50) return;
    _lastFrameMs = now;

    int n = snprintf(line, LOG_LEN, "FRAME t=%lu lost=%d id=%lu s=",
                     now, lost ? 1 : 0, (unsigned long)lostId);
    for (int i = 0; i < 8 && n < LOG_LEN - 1; i++) {
        n += snprintf(line + n, LOG_LEN - n, "%u%s",
                      this->robot->getSensor(i), (i < 7) ? "," : "");
    }
    Serial.println(line);
    pushLine(line);
}

void Debug::accelerateRobotForward() {
    for (int i = 0; i<=255; i+=10) {
        this->robot->goForward(i);
        delay(100);
    }
}

void Debug::printSensorsAndButtons() {
    // this->robot->updateAllSensors();

    for (int i = 0; i < 8; i++) {
        Serial.print(String(this->robot->getSensor(i)));
        if (i < 7) Serial.print(" | ");
    }
    Serial.print(String(" | Calib: ")
        + (robot->isCalibrateButtonPressed() ? "yes" : "no")
        + " | Start: "  + (robot->isStartButtonPressed() ? "yes" : "no") );
    Serial.println();
}

void Debug::accelerateRobotBackwards() {
    for (int i = 0; i<=255; i+=10) {
        this->robot->goBackwards(i);
        delay(100);
    }
}