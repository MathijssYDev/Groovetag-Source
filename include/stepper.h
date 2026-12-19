#pragma once

#include <Arduino.h>
#include "config.h"
#include <AccelStepper.h>


class Stepper {
    public:
    
        void begin();
        void update();
        void startSpin();
        void stopSpin();
    private:
        long FAR_STEPS;
};