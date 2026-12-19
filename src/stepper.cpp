#include "stepper.h"

namespace {
constexpr long FAR_STEPS = 1000000L;
bool isRunning = false;
} // namespace

AccelStepper stepper_(
    AccelStepper::FULL4WIRE,
    Pins::STEPPER_1,
    Pins::STEPPER_3, // Note: verify 28BYJ-48 coil order (IN1, IN3, IN2, IN4)
    Pins::STEPPER_2,
    Pins::STEPPER_4
);

void Stepper::begin() {
    stepper_.setMaxSpeed(Config::MOTOR_MAX_SPEED);
    stepper_.setAcceleration(Config::MOTOR_ACCELERATION);
}

void Stepper::startSpin() {
    const long dir = (Config::MOTOR_DIRECTION >= 0) ? 1L : -1L;
    isRunning = true;
    stepper_.setMaxSpeed(Config::MOTOR_MAX_SPEED);
    stepper_.setAcceleration(Config::MOTOR_ACCELERATION);
    stepper_.enableOutputs();
    stepper_.moveTo(stepper_.currentPosition() + (dir * 1000000L));

    Serial.println((String)(FAR_STEPS));
}

void Stepper::stopSpin() {
    isRunning = false;
    stepper_.stop();
}

void Stepper::update() {
    if (isRunning) {
        const long dir = (Config::MOTOR_DIRECTION >= 0) ? 1L : -1L;
        if (labs(stepper_.distanceToGo()) < (FAR_STEPS / 4)) {
            stepper_.moveTo(stepper_.currentPosition() + (dir * FAR_STEPS));
        }
    }

    stepper_.run();

    if (!isRunning && stepper_.distanceToGo() == 0) {
        stepper_.disableOutputs();
    }
}