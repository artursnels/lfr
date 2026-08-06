#include "Robot.h"
#include "PidTuner.h"
#include "Calibration.h"




Robot robot(40, 40, 2700);
PidTuner tuner("LFR", "changeme");
Calibration calib;

// ── Loop timing instrumentation ──
struct TimeStat {
    unsigned long min = 0xFFFFFFFF, max = 0, sum = 0;
    uint32_t n = 0;
    void add(unsigned long us) {
        if (us < min) min = us;
        if (us > max) max = us;
        sum += us; n++;
    }
    void reset() { min = 0xFFFFFFFF; max = 0; sum = 0; n = 0; }
};

TimeStat statRead;    // updateAllSensors()
TimeStat statTuner;   // handleClient()
TimeStat statLoop;    // full loop iteration
unsigned long lastLoopStart = 0;
unsigned long lastReportMs  = 0;
// Normalized 0..1000. A sensor counts as "on the line" above this.
static const uint16_t ON_LINE_NORM = 550;

// Index 0 is the RIGHTMOST sensor. Position weights, outer sensors weighted more.
static const bool SENSOR_INDEX0_IS_RIGHT = true;
static const int  POS_WEIGHTS[8] = { -14, -8, -4, -1, 1, 4, 8, 14 };

// Allow the inner wheel to reverse so a large error becomes a real pivot.
// This is what lets plain PD take a sharp corner: a corner is just a big error.
static const bool ALLOW_PIVOT = true;

// Error magnitude above which we treat the line as a committed turn, not a
// wiggle. Error scale runs to ~±14 (the outer POS_WEIGHTS). Tune on PVC:
// too low → gentle curves over-commit and overshoot; too high → real 90°s
// don't latch and it straightens out mid-corner.
static const float COMMIT_THRESH = 4.0f;

// ── State: just the things a PD controller needs. ──
float lastError       = 0.0f;
float lastStrongError = 0.0f;   // last error big enough to mean "real turn"


// Button edge detection.
bool          lastStartState = false;
unsigned long lastToggleMs   = 0;
bool          calibLast       = false;

// ─────────────────────────────────────────────────────────────────────────────
//  Read all sensors, normalize, return weighted-centroid error.
//  `found` is false only when nothing is above the cutoff.
// ─────────────────────────────────────────────────────────────────────────────
struct Line { bool found; float error; };

Line readLine() {
    long weightedSum = 0;
    long total       = 0;

    for (int i = 0; i < 8; i++) {
        uint16_t raw  = robot.getSensor(i);
        uint16_t norm = calib.normalize(i, raw);
        tuner._liveSensors[i] = norm;
        tuner._liveRaw[i]     = raw;

        if (norm > ON_LINE_NORM) {
            long w = (long)(norm - ON_LINE_NORM);   // how far over the cutoff
            weightedSum += w * POS_WEIGHTS[i];
            total       += w;
        }
    }

    if (total == 0) return { false, 0.0f };

    float error = (float)weightedSum / (float)total;   // continuous, ~±14
    if (SENSOR_INDEX0_IS_RIGHT) error = -error;         // +error => line on right
    return { true, error };
}

// ─────────────────────────────────────────────────────────────────────────────
//  Drive both wheels from signed speeds. At most one wheel is negative;
//  a negative wheel reverses via turnLeft/turnRight.
// ─────────────────────────────────────────────────────────────────────────────
void driveWheels(int leftSpeed, int rightSpeed) {
    if (leftSpeed >= 0 && rightSpeed >= 0) {
        robot.goForward((uint8_t)leftSpeed, (uint8_t)rightSpeed);
    } else if (leftSpeed < 0) {
        robot.turnLeft((uint8_t)rightSpeed, leftSpeed);   // right outer, left reverses
    } else {
        robot.turnRight((uint8_t)leftSpeed, rightSpeed);  // left outer, right reverses
    }
}

// ─────────────────────────────────────────────────────────────────────────────
//  PD steering. error>0 => line is to the right => steer right.
// ─────────────────────────────────────────────────────────────────────────────
void followPD(float error) {
    const float Kp   = tuner._Kp;
    const float Kd   = tuner._Kd;
    const int   base = tuner._baseSpeed;
    const int   maxS = tuner._maxSpeed;

    float derivative = error - lastError;
    lastError = error;

    float correction = (Kp * error) + (Kd * derivative);

    const int lo   = ALLOW_PIVOT ? -maxS : 0;
    int leftSpeed  = constrain(base + (int)correction, lo, maxS);
    int rightSpeed = constrain(base - (int)correction, lo, maxS);

    driveWheels(leftSpeed, rightSpeed);

    tuner._liveError      = (int)(error * 10);
    tuner._liveLeftSpeed  = leftSpeed;
    tuner._liveRightSpeed = rightSpeed;
}

// ─────────────────────────────────────────────────────────────────────────────
//  Calibration sweep. Robot sits ON the line; pivots right/left/right so every
//  sensor sees both line and floor. Blocking by design.
// ─────────────────────────────────────────────────────────────────────────────
void publishCalibration() {
    tuner._calibValid = calib.valid;
    for (int i = 0; i < 8; i++) {
        tuner._calibLo[i] = calib.lo[i];
        tuner._calibHi[i] = calib.hi[i];
    }
}

void runCalibration() {
    const int           sweepSpeed = tuner._baseSpeed;
    const unsigned long LEG_MS     = 700;

    robot.setBuzzerBuzzing(true); delay(80); robot.setBuzzerBuzzing(false);
    calib.reset();

    struct { int dir; unsigned long ms; } legs[] = {
        { +1, LEG_MS }, { -1, LEG_MS * 2 }, { +1, LEG_MS }
    };

    uint16_t frame[8];
    for (auto& leg : legs) {
        unsigned long start = millis();
        while (millis() - start < leg.ms) {
            if (leg.dir > 0) robot.turnRight(sweepSpeed, -sweepSpeed);
            else             robot.turnLeft (sweepSpeed, -sweepSpeed);
            robot.updateAllSensors();
            for (int i = 0; i < 8; i++) frame[i] = robot.getSensor(i);
            calib.observe(frame);
            delay(3);
        }
    }

    robot.stop();
    calib.save();
    publishCalibration();

    for (int k = 0; k < 2; k++) {
        robot.setBuzzerBuzzing(true);  delay(60);
        robot.setBuzzerBuzzing(false); delay(60);
    }
}

// ── Buttons ──
void handleCalibrateButton() {
    bool pressed = robot.isCalibrateButtonPressed() || tuner._calibrateRequest;
    if (pressed && !calibLast) {
        tuner._isGoing = false;
        runCalibration();
    }
    tuner._calibrateRequest = false;
    calibLast = robot.isCalibrateButtonPressed();
}

void handleStartButton() {
    bool pressed = robot.isStartButtonPressed();
    if (pressed && !lastStartState && (millis() - lastToggleMs > 200)) {
        tuner._isGoing = !tuner._isGoing;
        lastToggleMs   = millis();
        robot.setBuzzerBuzzing(true); delay(30); robot.setBuzzerBuzzing(false);
    }
    lastStartState = pressed;
}

// ─────────────────────────────────────────────────────────────────────────────
void setup() {
    Serial.begin(115200);
    robot.init();
    tuner.init();
    calib.begin();
    publishCalibration();
    robot.stop();
    if (!calib.valid) Serial.println(F("No calibration — press CALIBRATE on the line."));
}
// ─────────────────────────────────────────────────────────────────────────────
void loop() {
    // ── full-loop period, start-to-start (this is the dt your derivative sees) ──
    unsigned long now = micros();
    if (lastLoopStart != 0) statLoop.add(now - lastLoopStart);
    lastLoopStart = now;

    // ── report once/sec, AT THE TOP so the !_isGoing early-return can't skip it ──
    if (millis() - lastReportMs >= 1000) {
        lastReportMs = millis();
        unsigned long loopAvg  = statLoop.n  ? statLoop.sum  / statLoop.n  : 0;
        unsigned long readAvg  = statRead.n  ? statRead.sum  / statRead.n  : 0;
        unsigned long tunerAvg = statTuner.n ? statTuner.sum / statTuner.n : 0;
        Serial.printf("LOOP  min=%lu max=%lu avg=%lu us  (~%lu Hz, n=%lu)\n",
            statLoop.min, statLoop.max, loopAvg, loopAvg ? 1000000UL / loopAvg : 0, statLoop.n);
        Serial.printf("READ  min=%lu max=%lu avg=%lu us\n",
            statRead.min, statRead.max, readAvg);
        Serial.printf("TUNER min=%lu max=%lu avg=%lu us\n\n",
            statTuner.min, statTuner.max, tunerAvg);
        statLoop.reset(); statRead.reset(); statTuner.reset();
    }

    // ── tuner / WiFi servicing (suspected jitter source) ──
    unsigned long t = micros();
    tuner.handleClient();
    statTuner.add(micros() - t);

    handleCalibrateButton();
    handleStartButton();

    // Reset the state we keep, on any run-state change.
    static bool prevGoing = false;
    if (tuner._isGoing != prevGoing) {
        lastError       = 0.0f;
        lastStrongError = 0.0f;
        prevGoing       = tuner._isGoing;
    }

    // ── sensor read (the I2C floor) — runs even when stopped, which is what we want ──
    t = micros();
    robot.updateAllSensors();
    statRead.add(micros() - t);

    if (!tuner._isGoing) {
        robot.stop();
        tuner._liveLeftSpeed = tuner._liveRightSpeed = 0;
        return;
    }

    Line line = readLine();

    if (line.found) {
        // PD on the real error.
        followPD(line.error);

        // Remember the last error that was clearly a turn. This is the
        // direction replayed if the array clips off the line mid-pivot.
        if (fabsf(line.error) > COMMIT_THRESH) {
            lastStrongError = line.error;
        }
    } else {
        // Blind patch of a corner. Pivot at full authority, direction = last committed turn.
        if (lastStrongError != 0.0f) {
            int p = tuner._maxSpeed;
            if (lastStrongError > 0) driveWheels(+p, -p);   // line was right => pivot right
            else                     driveWheels(-p, +p);   // line was left  => pivot left
            tuner._liveError      = 0;
            tuner._liveLeftSpeed  = (lastStrongError > 0) ? +p : -p;
            tuner._liveRightSpeed = (lastStrongError > 0) ? -p : +p;
        } else {
            followPD(0.0f);
        }
    }
}