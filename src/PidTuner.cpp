//
// Created by User on 01.04.2026.
//

#include "PidTuner.h"
#include <WiFi.h>
#include "WebContent.h"
#include "Debug.h"


PidTuner::PidTuner(const char *ssid, const char *password) : server(80) {
    this->AP_PASS = password;
    this->AP_SSID = ssid;
}


void PidTuner::init() {
    loadPrefs();

    WiFi.softAP(AP_SSID, AP_PASS);
    Serial.print("AP started! Connect to WiFi: ");
    Serial.println(AP_SSID);
    Serial.print("Open: http://");
    Serial.println(WiFi.softAPIP());  // 192.168.4.1

    // Set up web server
    server.on("/",       [this]() {
        handleRoot();
    });
    server.on("/set",    [this]() {
        handleSet();
    });
    server.on("/save", [this]() {
        handleSave();
    });
    server.on("/resetI", [this]() {
        handleResetI();
    });
    server.on("/status", [this]() {
        handleStatus();
    });
    server.on("/toggle", [this]() {
        handleToggle();
    });
    server.on("/logs", [this]() {
        String out;
        out.reserve(4096);
        Debug::dumpLog(out);
        if (out.length() == 0) out = "(no log entries yet)";
        server.send(200, "text/plain", out);
    });
    server.on("/clearlogs", [this]() {
        Debug::clearLog();
        server.send(200, "text/plain", "cleared");
    });
    server.on("/calibrate", [this]() {
        _calibrateRequest = true;
        server.send(200, "text/plain", "calibrating");
    });
    server.on("/calib", [this]() {
        // Reports the stored calibration so the web page can display ranges.
        // _calibLo/_calibHi/_calibValid are filled by main after begin()/save().
        String j = "{\"valid\":";
        j += (_calibValid ? "true" : "false");
        j += ",\"lo\":[";
        for (int i = 0; i < 8; i++) { j += String(_calibLo[i]); if (i<7) j += ","; }
        j += "],\"hi\":[";
        for (int i = 0; i < 8; i++) { j += String(_calibHi[i]); if (i<7) j += ","; }
        j += "],\"raw\":[";
        for (int i = 0; i < 8; i++) { j += String(_liveRaw[i]); if (i<7) j += ","; }
        j += "]}";
        server.send(200, "application/json", j);
    });

    server.begin();

}

void PidTuner::handleResetI() {
    _integral = 0;
    server.send(200, "text/plain", "ok");
}

void PidTuner::handleToggle() {
    _isGoing = !_isGoing;
    server.send(200, "application/json",
                String("{\"go\":") + (_isGoing ? "true" : "false") + "}");
}

void PidTuner::handleStatus() {
    String json = "{";
    json += "\"go\":" + String(_isGoing ? "true" : "false") + ",";
    json += "\"lost\":" + String(_lost ? "true" : "false") + ",";
    json += "\"lostId\":" + String(_lostId) + ",";
    json += "\"Kp\":" + String(_Kp, 1) + ",";
    json += "\"Ki\":" + String(_Ki, 3) + ",";
    json += "\"Kd\":" + String(_Kd, 1) + ",";
    json += "\"baseSpd\":" + String(_baseSpeed) + ",";
    json += "\"maxSpd\":" + String(_maxSpeed) + ",";
    json += "\"lSpd\":" + String(_liveLeftSpeed) + ",";
    json += "\"rSpd\":" + String(_liveRightSpeed) + ",";
    json += "\"err\":" + String(_liveError) + ",";
    json += "\"s\":[";
    for (int i = 0; i < 8; i++) {
        json += String(_liveSensors[i]);
        if (i < 7) json += ",";
    }
    json += "]}";
    server.send(200, "application/json", json);
}

void PidTuner::handleClient() {
    server.handleClient();
}

void PidTuner::handleRoot() {
    server.send(200, "text/html", PAGE);
}

void PidTuner::handleSave() {
    savePrefs();
    server.send(200, "text/plain", "saved");
}

void PidTuner::handleSet() {
    if (server.hasArg("Kp"))      _Kp        = server.arg("Kp").toFloat();
    if (server.hasArg("Ki"))      _Ki        = server.arg("Ki").toFloat();
    if (server.hasArg("Kd"))      _Kd        = server.arg("Kd").toFloat();
    if (server.hasArg("baseSpd")) _baseSpeed = (uint8_t)server.arg("baseSpd").toInt();
    if (server.hasArg("maxSpd"))  _maxSpeed  = (uint8_t)server.arg("maxSpd").toInt();

    // reset integral when gains change
    _integral = 0;

    server.send(200, "text/plain", "ok");
}



void PidTuner::loadPrefs() {
    prefs.begin("pid", false);
    _Kp        = prefs.getFloat("Kp", 48.0);
    _Ki        = prefs.getFloat("Ki", 0.0);
    _Kd        = prefs.getFloat("Kd", 96.0);
    _baseSpeed = prefs.getUChar("baseSpd", 70);
    _maxSpeed  = prefs.getUChar("maxSpd", 90);
    prefs.end();
}



void PidTuner::savePrefs() {
    prefs.begin("pid", false);
    prefs.putFloat("Kp", _Kp);
    prefs.putFloat("Ki", _Ki);
    prefs.putFloat("Kd", _Kd);
    prefs.putUChar("baseSpd", _baseSpeed);
    prefs.putUChar("maxSpd", _maxSpeed);
    prefs.end();
}