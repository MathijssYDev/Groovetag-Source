#include <Arduino.h>
#include "config.h"
#include "esp_log.h"

#include "hardware.h"
#include "networking.h"
#include "bluetooth.h"
#include "flash.h"

// NetworkMan network_manager;

bool last_network_claimed_status = false;
long millis_shutdown_init = 0;
long millis_last_volume_change = 0;

bool deviceOn = true;
bool in_sleep_mode = false;

float volume = 0.0f;
float volume_new = 0.0f;

bool playing = false;
bool is_hosting_ap = false;

int32_t current_playing_nfc_code = -1;
bool nfc_updates_ready = false;

bool bluetooth_is_enabled = false;

static void sendNFCCode(int selected_code_) {
    if (selected_code_ == -1) {
        playing = false;
        //network_manager.sendPause();
        ledstrip.setState(DeviceState::CONNECTED_IDLE);
        stepper.stopSpin();
        return;
    }

    Serial.print("Scanned code: ");
    Serial.println(selected_code_);

    playing = true;

    ledstrip.setState(DeviceState::CONNECTED_PLAYING);
    stepper.startSpin();

    //network_manager.publishGroovetagCode(selected_code_);
}
static int callbackNFC(int selected_code_) {
    current_playing_nfc_code = selected_code_;

    // if (network_manager.current_network_state != DeviceState::NONE) {
    //     nfc_updates_ready = true;
    //     return 0;
    // };

    sendNFCCode(selected_code_);
    
    return 0;
}

void startup(){
    nfcreader.begin(callbackNFC);
    
    begin(); // Init all hardware devices
    enable(); // Enable all hardware devices (start device on)
    flashBegin(); // Reserve Flash space for data storage (credentials, palletes)
    
    long start_time = millis();
    while (millis() - start_time < Config::DEVICE_STARTUP_TIME)
    {
        updateHardware(true); // Give LEDS time to do startup animation before it goes network searching
    }
    // network_manager.begin();
}



void setup() {

    Serial.begin(115200);
    Serial.println();
    Serial.println("========================================");
    Serial.println(" Groovetag - ESP32 based - Test Version");
    Serial.println(" Mathijs Klaver");
    Serial.println("========================================");
    Serial.printf("\n\nReset reason: %d\n",
                  (int)esp_reset_reason());

    // xTaskCreatePinnedToCore(
    //     controlTask,
    //     "ControlTask",
    //     Config::CONTROL_TASK_STACK,
    //     nullptr,
    //     Config::CONTROL_TASK_PRIORITY,
    //     &controlTaskHandle,
    //     Config::CONTROL_TASK_CORE
    // );

    // xTaskCreatePinnedToCore(
    //     peripheralsTask,
    //     "PeripheralsTask",
    //     Config::PERIPHERALS_TASK_STACK,
    //     nullptr,
    //     Config::PERIPHERALS_TASK_PRIORITY,
    //     &peripheralsTaskHandle,
    //     Config::PERIPHERALS_TASK_CORE
    // );
    encoder.onSingleClick([]() {
        if (is_hosting_ap) {
            ESP.restart();
        }

        if (!playing) {
            // network_manager.sendUnpause();
            ledstrip.setState(DeviceState::CONNECTED_PLAYING);
            stepper.startSpin();
        } else {
            // network_manager.sendPause();
            ledstrip.setState(DeviceState::CONNECTED_IDLE);
            stepper.stopSpin();
        }
        playing = !playing;
    });
    encoder.onDoubleClick([]() {
        if (is_hosting_ap) {
            ESP.restart();
        }

        // network_manager.sendNext();
    });
    encoder.onTripleClick([]() {
        if (is_hosting_ap) {
            ESP.restart();
        }

        // network_manager.sendPrevious();
        if (is_hosting_ap) {
            ESP.restart();
        }
    });
    encoder.onMultiClick([]() {
        if (!is_hosting_ap) {
            stepper.stopSpin();
            // network_manager.startConfigAP("Groovetag-Setup");
        } else {
            ESP.restart();
        }
        is_hosting_ap = !is_hosting_ap;
    });
    encoder.onLongPress([]() {
        if (deviceOn) {
            millis_shutdown_init = millis();
            // network_manager.stopWiFi();
            disable();
            in_sleep_mode = true;
        } else {
            Serial.println("(EXITING SLEEPMODE)");
            in_sleep_mode = false;
            startup();
        }
        deviceOn = !deviceOn;
    });
    encoder.onVolumeChange([]() {
        int encoder_value = encoder.getValue();
        millis_last_volume_change = millis();
        volume_new = (float) encoder_value / ((float) Config::ENCODER_MAX / 100.0f) * 0.01f;
        
        // if (strcmp(network_manager.stream_mode, "http") == 0) {
            // ma_http_audio::set_volume(volume);
        // }

    });


    startup();
}

void loop() {
    updateHardware(deviceOn); // NFC reader, LED, Encoder, Motor

    if(in_sleep_mode) {
        if (millis()-millis_shutdown_init >= 3000) {
            Serial.println("(ENTERING SLEEPMODE)");
            esp_light_sleep_start();
            millis_shutdown_init = millis();
        }
        return;
    }

    if ((millis() - millis_last_volume_change >= Config::NETWORK_MQTT_VOLUME_INTERVAL && millis_last_volume_change != 0 ) || abs(volume - volume_new) >= Config::NETWORK_MQTT_VOLUME_MAX_STEPS) {
        millis_last_volume_change = 0;
        volume = volume_new;
        // network_manager.sendVolume(volume);
    }

    // network_manager.update();
    // if (network_manager.current_network_state != DeviceState::NONE) {
        
    //     last_network_claimed_status = true;
    //     ledstrip.setState(network_manager.current_network_state);

    // } else if (last_network_claimed_status) {

    //     last_network_claimed_status = false;
    //     ledstrip.setState(DeviceState::CONNECTED_IDLE);

    //     if (nfc_updates_ready) {
    //         nfc_updates_ready = false;
    //         sendNFCCode(current_playing_nfc_code);
    //     }
    // }

}
