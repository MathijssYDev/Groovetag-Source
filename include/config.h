#pragma once

enum DeviceState {
    STARTING,
    HOSTING_HOTSPOT,
    SEARCHING_NETWORK,
    NETWORK_ERROR,
    NETWORK_HOMEASSISTANT_SEARCHING,
    STOPPING,
    CONNECTED_IDLE,
    CONNECTED_PLAYING,
    NONE
};

// Hardware pin assignments
namespace Pins {
    constexpr int I2S_BCLK = 26;
    constexpr int I2S_LRC  = 25;
    constexpr int I2S_DOUT = 22;

    constexpr int STEPPER_1 = 16;
    constexpr int STEPPER_2 = 17;
    constexpr int STEPPER_3 = 18;
    constexpr int STEPPER_4 = 19;
    
    constexpr int RC522_SS   = 5;
    constexpr int RC522_RST  = 21;
    constexpr int RC522_SCK  = 14;
    constexpr int RC522_MISO = 27;
    constexpr int RC522_MOSI = 13;
    constexpr int RC522_IRQ = 4;

    constexpr int ENCODER_A  = 32;
    constexpr int ENCODER_B  = 33;
    constexpr int ENCODER_SW = 23;
    constexpr gpio_num_t WAKEUP_PIN = GPIO_NUM_23; // Should be the same as ENCODER_SW

    constexpr int LED = 15;
}

namespace Config {
    constexpr int DEVICE_STARTUP_TIME = 2000; // Time for startup LED animation

    constexpr int LED_COUNT = 32;
    constexpr int LED_BRIGHTNESS = 70;
    constexpr uint32_t LED_UPDATE_INTERVAL_MS = 20;

    constexpr uint32_t BUTTON_DEBOUNCE_MS = 35;
    constexpr int ENCODER_MIN = 0;
    constexpr int ENCODER_MAX = 100; // Amount of turns for from 0-100%
    constexpr int BUTTON_LONG_HOLD_MS = 1000;
    constexpr int BUTTON_CLICK_TIMEOUT_MS = 300;

    constexpr float MOTOR_MAX_SPEED = 200.0f;
    constexpr float MOTOR_ACCELERATION= 70.0f;
    constexpr long MOTOR_DIRECTION = 1;

    constexpr size_t AUDIO_HTTP_SAMPLE_RATE = 44100;
    constexpr size_t AUDIO_HTTP_READ_BUF_SIZE = 2048;
    constexpr size_t AUDIO_HTTP_URL_MAX_LEN = 256;
    constexpr size_t AUDIO_HTTP_CHANNELS = 1;
    constexpr size_t AUDIO_HTTP_BITS_PER_SAMPLE = 16;
    constexpr size_t AUDIO_HTTP_JITTER_BUF_BYTES = 32768; // ~170-340 ms depending on mono/stereo
    constexpr size_t AUDIO_HTTP_PREBUFFER_THRESHOLD = 12288; // Start feeding I2S once buffered
    constexpr int32_t AUDIO_HTTP_GAIN_SHIFT     = 15;
    constexpr int32_t AUDIO_HTTP_GAIN_UNITY_Q15 = 32768;
    constexpr float   AUDIO_HTTP_DEFAULT_VOLUME = 0.15f;
    constexpr float   AUDIO_HTTP_VOLUME_MULTIPLIER = 0.01f;

    constexpr const char* AUDIO_BT_DEVICE_NAME = "Groovetag BT";
    constexpr uint32_t    AUDIO_BT_SAMPLE_RATE = 44100;
    constexpr uint8_t     AUDIO_BT_CHANNELS = 2;          // A2DP PCM is 16-bit stereo
    constexpr uint8_t     AUDIO_BT_BITS_PER_SAMPLE = 16;
    constexpr size_t      AUDIO_BT_JITTER_BUF_BYTES = 24576; // Keep modest on no-PSRAM ESP32 alongside BT stack
    constexpr size_t      AUDIO_BT_PREBUFFER_THRESHOLD = 8192; // Start feeding I2S once buffered
    constexpr size_t      AUDIO_BT_WORK_BUF_SIZE = 1024;
    constexpr size_t      AUDIO_BT_I2S_BUF_SIZE = 512;
    constexpr int         AUDIO_BT_I2S_BUF_COUNT = 8;
    constexpr int32_t     AUDIO_BT_GAIN_SHIFT = 15;
    constexpr int32_t     AUDIO_BT_GAIN_UNITY_Q15 = 32768;
    constexpr float       AUDIO_BT_DEFAULT_VOLUME = 0.15f;
    constexpr float       AUDIO_BT_VOLUME_MULTIPLIER = 0.01f;
    constexpr uint32_t    AUDIO_BT_TASK_STACK = 6144;
    constexpr UBaseType_t AUDIO_BT_TASK_PRIORITY = 5;
    constexpr BaseType_t  AUDIO_BT_TASK_CORE = 1;
    constexpr bool        AUDIO_BT_AUTO_RECONNECT = false;

    constexpr uint32_t NFC_REPEAT_INTERVAL_MS = 500;
    constexpr uint32_t NFC_HEADER_LENGTH = 2;
    constexpr uint32_t NFC_DATABLOCK = 4;
    constexpr uint32_t NFC_MISSING_THRESHOLD = 2;

    constexpr uint32_t CONTROL_TASK_STACK = 4096;
    constexpr UBaseType_t CONTROL_TASK_PRIORITY = 3;
    constexpr BaseType_t CONTROL_TASK_CORE = 1;

    constexpr uint32_t PERIPHERALS_TASK_STACK = 6144;
    constexpr UBaseType_t PERIPHERALS_TASK_PRIORITY = 1;
    constexpr BaseType_t PERIPHERALS_TASK_CORE = 0;

    constexpr long NETWORK_WIFI_RECONNECT_INTERVAL = 10000;
    constexpr long NETWORK_MQTT_SEARCH_INTERVAL = 2000;
    constexpr const char* NETWORK_MQTT_TOPIC = "groovetag/cmd";
    constexpr long NETWORK_MQTT_VOLUME_INTERVAL = 100; // Time to wait before sending volume update, else network is spammed with updates (overload)
    constexpr float NETWORK_MQTT_VOLUME_MAX_STEPS = 0.05f; // volume interval can make it that when you rotate a lot, the steps get large so it jumps from 0 to 50% f.e. , this is the max step afterwhich it still sends a update (1.0f = 100%) 

    constexpr int EEPROM_SIZE = 2048; // reserve bytes in FLASH

    constexpr float DEFAULT_VOLUME = 0.15; // %
}
