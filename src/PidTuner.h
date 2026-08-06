//
// Created by User on 01.04.2026.
//

#ifndef LINE_FOLLOWER_PIDTUNER_H
#define LINE_FOLLOWER_PIDTUNER_H
#include <Preferences.h>
#include <WebServer.h>


class PidTuner {
private:
    Preferences prefs;
    const char* AP_SSID;
    const char* AP_PASS;
    WebServer server;


    void savePrefs();
    void loadPrefs();
    void handleRoot();
    void handleSet();
    void handleSave();
    void handleResetI();
    void handleStatus();
    void handleToggle();


public:
    volatile bool _isGoing = false;   // shared run/stop state (web + hardware button)
    volatile bool _lost = false;      // is the line currently lost?
    volatile uint32_t _lostId = 0;    // unique id incremented on each new loss
    volatile bool _calibrateRequest = false;  // web "calibrate" button → main loop
    // Mirror of the stored calibration, pushed by main so /calib can serve it.
    bool     _calibValid = false;
    uint16_t _calibLo[8] = {0};
    uint16_t _calibHi[8] = {0};
    uint8_t _baseSpeed, _maxSpeed;
    float _Kp, _Ki, _Kd;
    volatile int _liveLeftSpeed = 0;
    volatile int _liveRightSpeed = 0;
    volatile int _liveError = 0;
    long _integral = 0;
    volatile uint16_t _liveSensors[8] = {0};   // normalized 0..1000
    volatile uint16_t _liveRaw[8] = {0};        // raw inverted getSensor() values

    PidTuner(const char *ssid, const char *password);
    void init();
    void handleClient();

};


#endif //LINE_FOLLOWER_PIDTUNER_H