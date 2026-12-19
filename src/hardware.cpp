#include "hardware.h"

Encoder encoder;
Stepper stepper;
Led ledstrip;
NFCReader nfcreader;

void begin() {

    encoder.begin();
    stepper.begin();
    ledstrip.begin();

    // Stop playback
    // audio.stop();
    
}
long nfc_repeat_interval_last = millis();

void updateHardware(bool deviceOn) {
    long now = millis();

    encoder.update();
    ledstrip.update();
    if (!deviceOn) return;

    stepper.update();

    bool irqFired = nfcreader.nfcIrqTriggered;
    uint32_t interval = irqFired ? 0 : Config::NFC_REPEAT_INTERVAL_MS;

    if ((uint32_t)(now - nfc_repeat_interval_last) >= interval) {
        nfc_repeat_interval_last = now;
        nfcreader.nfcIrqTriggered = false;

        nfcreader.update();
        nfcreader.mfrc522.PCD_WriteRegister(nfcreader.mfrc522.ComIrqReg, 0x7F);

        stepper.update();
    }
}

void enable() {
    encoder.enabled();
    
    ledstrip.setState(DeviceState::STARTING);
}

void disable() {
    encoder.enabled(false);
    stepper.stopSpin();

    ledstrip.setState(DeviceState::STOPPING);
}