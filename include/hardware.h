#pragma once

#include <Arduino.h>
#include "config.h"
#include "encoder.h"
#include "stepper.h"
#include "led.h"
#include "nfc.h"

extern Encoder encoder;
extern Stepper stepper;
extern Led ledstrip;
extern NFCReader nfcreader;




void begin();
void enable();
void disable();

void updateHardware(bool deviceOn);