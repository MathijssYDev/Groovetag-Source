#pragma once

#include <Arduino.h>
#include "config.h"
#include <MFRC522.h>
#include <SPI.h>
#include <cstring>


class NFCReader {
    public:
    
        void begin(int (*callback)(int));
        void update();

        bool writeNFC(int32_t value);
        bool readNFC(int32_t& value);

        volatile bool nfcIrqTriggered = false;
        static void onNfcIrq();

        bool cardWasPresent = false;

        static NFCReader* instance;

        MFRC522 mfrc522;
        
    private:
        

        bool authenticate();
        
};