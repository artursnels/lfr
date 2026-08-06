//
// Created by User on 07.03.2026.
//

#include "Robot.h"
#include "Arduino.h"
#include "PinDefinitions.h"
#include "Wire.h"
#include "i2c_adc_ads7828.h"




Robot::Robot(uint8_t leftSpeed, uint8_t rightSpeed, uint16_t blackThreshold) : device(0, SINGLE_ENDED | REFERENCE_ON | ADC_ON) {
    this->blackThreshold=blackThreshold;
    this->rightSpeed=rightSpeed;
    this->leftSpeed=leftSpeed;

    this->adc=&device;
    for(int i = 0; i < 8; i++) {
        sensors[i] = adc->channel(i);
    }

}

/**
 * @brief robota inicializators (lai tiktu definēti visi pins). OBLIGĀTI JĀIZSAUC
 */
void Robot::init() {


    // i2c
    Wire.begin(PIN_SDA, PIN_SCL);


    // init ze adc.
    ADS7828::begin();
    Wire.setClock(400000);

    // UI stuff
    pinMode(PIN_BUZZER, OUTPUT);
    pinMode(PIN_CALIBRATE_BUTTON, INPUT_PULLUP);
    pinMode(PIN_START_BUTTON, INPUT_PULLUP);

    // tb6612fng (motor driver) controls
    // left motor
    pinMode(PIN_LEFT_BACKWARDS, OUTPUT);
    pinMode(PIN_LEFT_FORWARD, OUTPUT);
    pinMode(PIN_LEFT_PWM, OUTPUT);

    // right motor
    pinMode(PIN_RIGHT_FORWARD, OUTPUT);
    pinMode(PIN_RIGHT_BACKWARDS, OUTPUT);
    pinMode(PIN_RIGHT_PWM, OUTPUT);

}

Robot::~Robot() {

}


/**
 * @brief iegūst noteiktā infrasarkanā masīva sensora vērtību.
 * @param channel kurš sensors (no labās puses)
 */
uint16_t Robot::getSensor(int channel) {
    return inverse(sensorReadings[channel % 8]);
}

/**
 * @brief aktuālos infrasarkanā masīva sensoru vērtības ievieto masīvā
 * @param arr masīvs, kurā ievieto aktuālās vērtības
 */
void Robot::updateAllSensors(uint16_t* arr) {
    ADS7828::updateAll();
    for (int i = 0; i < 8; i++) {
        arr[i] = sensors[i]->sample();          // single reading, no averaging
    }
}

/**
 * @brief aktuālos infrasarkanā masīva sensoru vērtības ievieto Robot#sensorReadings masīvā
 */
void Robot::updateAllSensors() {
    this->updateAllSensors(this->sensorReadings);
}

/**
 * @brief definē no kura brīža "balts kļūst par melnu"
 * @param value analoga vērtība no 0-4095
 */
void Robot::setBlackThreshold(uint16_t value) {
    if (value > 4095) value = 4095;
    this->blackThreshold=inverse(value);
}

/**
 * @brief uzstāda kreisā motora ātrumu
 * @param speed kreisā motora PWM ātrums (0-255)
 */
void Robot::setLeftSpeed(uint8_t speed) {
    this->leftSpeed=speed;
}
/**
 * @brief uzstāda laba motora ātrumu
 * @param speed labā motora PWM ātrums (0-255)
 */
void Robot::setRightSpeed(uint8_t speed) {
    this->rightSpeed=speed;
}


/**
 * @brief braukt uz priekšu ar uzstādītajām vērtībām no setRight/LeftSpeed
 */

void Robot::goForward() {
    prepareForward();
    analogWrite(PIN_LEFT_PWM, this->leftSpeed);
    analogWrite(PIN_RIGHT_PWM, this -> rightSpeed);
}

/**
 * @brief braukt uz priekšu ar noteiktu un vienotu ātrumu abās pusēs
 * @param speed abu motoru PWM ātrums (0-255)
 */
void Robot::goForward(uint8_t speed) {
    prepareForward();
    analogWrite(PIN_LEFT_PWM, speed);
    analogWrite(PIN_RIGHT_PWM, speed);
}

/**
 * @brief braukt uz priekšu ar noteiktiem ātrumiem katrā pusē
 * @param left kreisā motora PWM ātrums (0-255)
 * @param right labā motora PWM ātrums (0-255)
 *
 */
void Robot::goForward(uint8_t left, uint8_t right) {
    prepareForward();
    analogWrite(PIN_LEFT_PWM, left);
    analogWrite(PIN_RIGHT_PWM, right);
}

/**
 * @brief funkcija, lai nobremzētu UZREIZ.
 */
void Robot::stop() {
    digitalWrite(PIN_LEFT_FORWARD, HIGH);
    digitalWrite(PIN_LEFT_BACKWARDS, HIGH);
    digitalWrite(PIN_RIGHT_FORWARD, HIGH);
    digitalWrite(PIN_RIGHT_BACKWARDS, HIGH);

    analogWrite(PIN_LEFT_PWM, 255);
    analogWrite(PIN_RIGHT_PWM, 255);
}


/**
 * @brief funkcija, lai nobremzētu lēni (tā kā kad atlaiž gāzes pedāli + dabīga pretestība)
 */
void Robot::brake() {
    digitalWrite(PIN_LEFT_FORWARD, LOW);
    digitalWrite(PIN_LEFT_BACKWARDS, LOW);
    digitalWrite(PIN_RIGHT_FORWARD, LOW);
    digitalWrite(PIN_RIGHT_BACKWARDS, LOW);

    analogWrite(PIN_LEFT_PWM, 0);
    analogWrite(PIN_RIGHT_PWM, 0);
}

/**
 * @brief Pagriezt robotu pa kreisi
 * @param outerSpeed ārējā (labā) motora ātrums (0-255)
 * @param innerSpeed  iekšējā (kreisā) motora ātrums — pozitīvs = uz priekšu, negatīvs = atpakaļ
 */
void Robot::turnLeft(uint8_t outerSpeed, int innerSpeed) {
    digitalWrite(PIN_RIGHT_FORWARD,   HIGH);
    digitalWrite(PIN_RIGHT_BACKWARDS, LOW);
    digitalWrite(PIN_LEFT_FORWARD,    innerSpeed >= 0 ? HIGH : LOW);
    digitalWrite(PIN_LEFT_BACKWARDS,  innerSpeed >= 0 ? LOW  : HIGH);

    analogWrite(PIN_RIGHT_PWM, outerSpeed);
    analogWrite(PIN_LEFT_PWM,  (uint8_t)abs(innerSpeed));
}

/**
 * @brief Pagriezt robotu pa labi
 * @param outerSpeed ārējā (kreisā) motora ātrums (0-255)
 * @param innerSpeed  iekšējā (labā) motora ātrums — pozitīvs = uz priekšu, negatīvs = atpakaļ
 */
void Robot::turnRight(uint8_t outerSpeed, int innerSpeed) {
    digitalWrite(PIN_LEFT_FORWARD,    HIGH);
    digitalWrite(PIN_LEFT_BACKWARDS,  LOW);
    digitalWrite(PIN_RIGHT_FORWARD,   innerSpeed >= 0 ? HIGH : LOW);
    digitalWrite(PIN_RIGHT_BACKWARDS, innerSpeed >= 0 ? LOW  : HIGH);

    analogWrite(PIN_LEFT_PWM,  outerSpeed);
    analogWrite(PIN_RIGHT_PWM, (uint8_t)abs(innerSpeed));
}

/**
 * @brief Nosaka, vai kalibrēšanas poga tiek turēta
 * @return Kalibrēšanas pogas statuss (true/false)
 */
bool Robot::isCalibrateButtonPressed() {
    return !digitalRead(PIN_CALIBRATE_BUTTON);
}
/**
 * @brief Nosaka, vai starta poga tiek turēta
 * @return Starta pogas statuss (true/false)
 */
bool Robot::isStartButtonPressed() {
    return !digitalRead(PIN_START_BUTTON);
}
/**
 * @brief to buzz or not to buzz, that is the question
 * @param shouldBuzzyBuzz nosaka, vai buzzerim ir jāskan
 */
void Robot::setBuzzerBuzzing(bool shouldBuzzyBuzz) {
    digitalWrite(PIN_BUZZER, shouldBuzzyBuzz);
}

/**
 * @brief getter funkcija, ar ko dabūn melnās krāsas slieksni.
 * @return melnās krāsas slieksnis
 */
uint16_t Robot::getBlackThreshold() {
    return this->blackThreshold;
}

/**
 * @brief getter funkcija, ar ko dabūn kreisā motora ātrumu
 * @return kreisā motora ātrums
 */
uint8_t Robot::getLeftSpeed() {
    return this->leftSpeed;
}

/**
 * @brief getter funkcija, ar ko dabūn labā motora ātrumu
 * @return labā motora ātrums
 *
 */
uint8_t Robot::getRightSpeed() {
    return this->rightSpeed;
}

/**
 * @brief uzstādīt, lai mašīna brauc atmuguriski
 * @param speed motoru PWM ātrums (0-255). Noklusējums: 255
 */
void Robot::goBackwards(uint8_t speed) {
    digitalWrite(PIN_LEFT_FORWARD, LOW);
    digitalWrite(PIN_RIGHT_FORWARD, LOW);
    digitalWrite(PIN_LEFT_BACKWARDS, HIGH);
    digitalWrite(PIN_RIGHT_BACKWARDS, HIGH);
    analogWrite(PIN_LEFT_PWM, speed);
    analogWrite(PIN_RIGHT_PWM, speed);
}

/**
 * @brief DRY funkcija, lai nevajag rakstīt to pašu 3 reizes funkcijās goForward();
 */
void Robot::prepareForward() {
    digitalWrite(PIN_LEFT_BACKWARDS, LOW);
    digitalWrite(PIN_RIGHT_BACKWARDS, LOW);
    digitalWrite(PIN_LEFT_FORWARD, HIGH);
    digitalWrite(PIN_RIGHT_FORWARD, HIGH);
}


int Robot::inverse(int input) {
    return 4095-input;
}
