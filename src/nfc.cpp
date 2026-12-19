#include "nfc.h"

volatile bool nfcIrqTriggered = false;

NFCReader* NFCReader::instance = nullptr;

int (*callback)(int);

void IRAM_ATTR NFCReader::onNfcIrq() {
    if (instance != nullptr) {
        instance->nfcIrqTriggered = true;
    }
}

void NFCReader::begin(int (*callback_)(int)) {
    callback = callback_;
    instance = this;

    pinMode(Pins::RC522_SS, OUTPUT);
    digitalWrite(Pins::RC522_SS, HIGH);

    SPI.begin(
        Pins::RC522_SCK,
        Pins::RC522_MISO,
        Pins::RC522_MOSI,
        Pins::RC522_SS
    );

    delay(10);

    mfrc522.PCD_Init();

    // Enable Rx interrupt (active-low on IRQ) and clear stale IRQ flags
    mfrc522.PCD_WriteRegister(mfrc522.ComIEnReg, 0x20);
    mfrc522.PCD_WriteRegister(mfrc522.ComIrqReg, 0x7F);

    pinMode(Pins::RC522_IRQ, INPUT_PULLUP);
    attachInterrupt(digitalPinToInterrupt(Pins::RC522_IRQ), onNfcIrq, FALLING);
}

bool NFCReader::readNFC(int32_t& value) {
    byte buffer[18];
    byte size = sizeof(buffer);

    // NTAG pages are readable without authentication
    MFRC522::StatusCode status = mfrc522.MIFARE_Read(
        Config::NFC_DATABLOCK,
        buffer,
        &size
    );

    if (status != MFRC522::STATUS_OK) {
        Serial.println(mfrc522.GetStatusCodeName(status));
        return false;
    }

    memcpy(&value, buffer, sizeof(value));
    return true;
}

bool NFCReader::writeNFC(int32_t value) {
    byte buffer[4];
    memcpy(buffer, &value, sizeof(value));

    // NTAG writes one 4-byte page
    MFRC522::StatusCode status = mfrc522.MIFARE_Ultralight_Write(
        Config::NFC_DATABLOCK,
        buffer,
        4
    );

    if (status != MFRC522::STATUS_OK) {
        Serial.println(mfrc522.GetStatusCodeName(status));
        return false;
    }

    return true;
}

void NFCReader::update() {
    static uint8_t missingCount = 0;

    // Ensure RxIEn stays enabled if any PCD call touches interrupts
    mfrc522.PCD_WriteRegister(mfrc522.ComIEnReg, 0x20);

    if (!cardWasPresent) {
        if (mfrc522.PICC_IsNewCardPresent() && mfrc522.PICC_ReadCardSerial()) {
            missingCount = 0;

            // if (writeNFC(123456)) {
            //     Serial.println("Write successful!");
            // }

            int32_t number = 0;
            if (readNFC(number)) {
                callback(number);
            }

            cardWasPresent = true;
        }
    } else {
        byte atqa[2];
        byte atqaSize = sizeof(atqa);
        mfrc522.PCD_WriteRegister(mfrc522.TxModeReg, 0x00);
        mfrc522.PCD_WriteRegister(mfrc522.RxModeReg, 0x00);
        mfrc522.PCD_WriteRegister(mfrc522.ModWidthReg, 0x26);

        MFRC522::StatusCode reqStatus = mfrc522.PICC_RequestA(atqa, &atqaSize);

        if (reqStatus == MFRC522::STATUS_OK || reqStatus == MFRC522::STATUS_COLLISION) {
            missingCount = 0;
        } else {
            missingCount++;
            if (missingCount >= Config::NFC_MISSING_THRESHOLD) {
                Serial.println("Card removed!");
                callback(-1);
                mfrc522.PICC_HaltA();
                cardWasPresent = false;
                missingCount = 0;
            }
        }
    }
}