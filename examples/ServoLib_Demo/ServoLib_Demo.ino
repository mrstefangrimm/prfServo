/*
This example uses the Servo library "Servo.h".

This demo will drive 2 servos, one after the other
on the pins 9 and 10 of your Arduino.

Written by Stefan Grimm, 2018 - 2025.
Released into the public domain.
*/
#include "Arduino.h"
#include <Servo.h>
#include "prfServo.h"

// The template prfDemoImplServoLib is for demonstration purposes. You are going to write your own implementation for your project.
template<typename T>
class prfDemoImplServoLib :  public prfServoImplBase<uint16_t> {
  public:
  void begin() {
    pinMode(9, OUTPUT);
    pinMode(10, OUTPUT);

    _servo0.attach(9);
    _servo1.attach(10);
  }

  void get(float** coefficients) const {
    coefficients[0][0] = 0; //600;
    coefficients[0][1] = 180; //2300 - 600;
    coefficients[1][0] = 0; //600;
    coefficients[1][1] = 180; //2300 - 600;
  }
  
  void write(uint8_t num, uint16_t servoVal) {
    if (num == 0) {
      _servo0.write(servoVal);
    } else {
      _servo1.write(servoVal);
    }
  }
  
  private:
  T _servo0, _servo1;
};
prfDemoImplServoLib<Servo> impl;
prfServo<uint8_t, float, uint16_t> servoAtPin9and10(&impl, 0b00000101); // 00 00 01 01. First 2 servos have order '01'. 1st order: a + b*x

// the setup function runs once when you press reset or power the board
void setup() {
  Serial.begin(9600);
  Serial.println("Polynomial Regression Fit (prf) Servo test!");
  
  servoAtPin9and10.begin();
}

const uint16_t leftUnloadPos = 0;
const uint16_t rightUnloadPos = 180;

const uint16_t cardAPos = 60;
const uint16_t cardBPos = 90;
const uint16_t cardCPos = 120;


// the loop function runs over and over again forever
void loop() {

  for (int num = 0; num < 2; num++) {
    for (float f = 0; f < 1.0; f += 0.01) {
      servoAtPin9and10.write(num, f);
      delay(20);
    }

    //delay(500);
  
    for (float f = 1.0; f > 0.0; f -= 0.01) {
      servoAtPin9and10.write(num, f);
      delay(20);
    }

    //delay(500);
  }
}

