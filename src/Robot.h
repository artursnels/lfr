//
// Created by User on 07.03.2026.
//

#ifndef LINE_FOLLOWER_ACTIONS_H
#define LINE_FOLLOWER_ACTIONS_H
#include <cstdint>
#include "i2c_adc_ads7828.h"


class Robot {
private:
    uint16_t  sensorReadings[8] = {0,0,0,0,0,0,0,0};

    ADS7828Channel* sensors[8]{};
    ADS7828 device;
    ADS7828* adc;
    uint16_t prevSample[8] = {0};
    uint16_t  blackThreshold = 2000;
    uint8_t leftSpeed = 200;
    uint8_t rightSpeed = 200;

    void prepareForward();

public:

    Robot(uint8_t leftSpeed=200, uint8_t rightSpeed=200, uint16_t blackThreshold=2000);
    ~Robot();
    void init();
    uint16_t getSensor(int channel);
    void updateAllSensors(uint16_t *arr);
    void updateAllSensors();
    void setBlackThreshold(uint16_t value);
    void setLeftSpeed(uint8_t speed);
    void setRightSpeed(uint8_t speed);
    void goForward();
    void goForward(uint8_t speed);
    void goForward(uint8_t left, uint8_t right);
    void stop();
    void turnLeft(uint8_t outerSpeed, int innerSpeed = 0);
    void turnRight(uint8_t outerSpeed, int innerSpeed = 0);
    bool isCalibrateButtonPressed();
    bool isStartButtonPressed();
    void brake();
    int inverse(int input);
    void setBuzzerBuzzing(bool shouldBuzzyBuzz);
    uint16_t getBlackThreshold();
    uint8_t getLeftSpeed();
    uint8_t getRightSpeed();
    void goBackwards(uint8_t speed=255);


};


#endif //LINE_FOLLOWER_ACTIONS_H