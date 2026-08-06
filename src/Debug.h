//
// Created by User on 17.03.2026.
//

#ifndef LINE_FOLLOWER_DEBUG_H
#define LINE_FOLLOWER_DEBUG_H
#include <cstdint>
#include <Arduino.h>
#include "Robot.h"


class Debug {
private:
    Robot* robot;
    bool          _lastLost     = false;
    bool          _started      = false;
    unsigned long _lastFrameMs  = 0;

    // ── In-RAM log ring buffer (also mirrored to Serial) ──
    // Fixed capacity so it can never exhaust the heap. When full, the oldest
    // line is overwritten. The web "see logs" route reads this out.
    static const int  LOG_LINES = 500;     // ~80 lines of history
    static const int  LOG_LEN   = 96;     // max chars per line
    static char       _buf[LOG_LINES][LOG_LEN];
    static int        _head;              // next write slot
    static int        _count;             // how many slots are filled
    static void pushLine(const char* s);

public:
    Debug(Robot* robot);
    void printSensorsAndButtons();
    void accelerateRobotForward();
    void accelerateRobotBackwards();
    void logFrame(bool lost, uint32_t lostId);

    // Dump the ring buffer (oldest→newest) into out, capped at maxLen.
    static void dumpLog(String& out);
    static void clearLog();
};


#endif //LINE_FOLLOWER_DEBUG_H