#pragma once

#include <Arduino.h>
#include "config.h"
#include <Adafruit_NeoPixel.h>
#include <cstdint>

class Led {
    public:
        void begin();
        void update();
        void enable();
        
        void setState(DeviceState state);

        void setPalette(int8_t palette[]);
        int8_t* getPalette();

    private:
        
};