#include "networking.h"
#include "spotify.cpp"
#include "accesspoint.cpp"


namespace Networking {

DeviceState current_network_state = DeviceState::NONE;

static char ssid[256] = "FamKlaver";
static char password[256] = "Roger572";
static char mqtt_server[16] = "192.168.243.72";
static int16_t mqtt_port = 1883;
static char mqtt_user[128] = "mqttuser";
static char mqtt_pass[128] = "openpost";
static char device_id[128] = "gt1";
static char device_name[128] = "Groovetag";

static char control_mode[16] = "mqtt";
static char stream_mode[16] = "disabled";
static char spotify_client_id[128] = "";
static char spotify_client_secret[128] = "";
static char spotify_refresh_token[512] = "";

static char http_streaming_server[256] = "192.168.243.72";

float current_volume = Config::AUDIO_DEFAULT_VOLUME;

static bool bluetooth_used = false;
static volatile bool s_net_task_running = false;
static TaskHandle_t s_net_task_handle = nullptr;
static portMUX_TYPE s_net_mux = portMUX_INITIALIZER_UNLOCKED;
static SemaphoreHandle_t s_mqtt_mutex = nullptr;

static const byte DNS_PORT = 53;

unsigned long last_client_connecting_check = 0;
unsigned long last_wifi_reconnect = 0;
bool last_was_connected = false;
bool last_check_client_disconnected = false;

WiFiClientSecure spotify_tls_client;

TaskHandle_t networkingHandle = nullptr;

void scanWiFiNetworks() {
    Serial.println("\nScanning for WiFi networks...");
    int networks = WiFi.scanNetworks();
    if (networks == 0) {
        Serial.println("No networks found.");
        return;
    }
    Serial.printf("Found %d networks:\n\n", networks);
    for (int i = 0; i < networks; i++) {
        Serial.printf(
            "%2d | SSID: %-32s | RSSI: %4d dBm | CH: %2d | Encryption: %s\n",
            i + 1,
            WiFi.SSID(i).c_str(),
            WiFi.RSSI(i),
            WiFi.channel(i),
            WiFi.encryptionType(i) == WIFI_AUTH_OPEN ? "OPEN" : "SECURED"
        );
    }
    WiFi.scanDelete();
}

void network_task(void* pvParam) {
    (void)pvParam;
    for (;;) {

        if (WiFi.status() != WL_CONNECTED && strcmp(stream_mode, "bluetooth") != 0) {
            unsigned long now = millis();
            if (now - last_wifi_reconnect >= Config::NETWORK_WIFI_RECONNECT_INTERVAL) {
                last_wifi_reconnect = now;
                Serial.printf("Device cant establish WiFi connection. Reconnecting.. \"%s\"\n", ssid);
                WiFi.reconnect();
                scanWiFiNetworks();
            }

            if (last_was_connected) {
                last_was_connected = false;
                Serial.printf("Device lost WiFi connection with \"%s\"\n", ssid);
            }

            current_network_state = DeviceState::SEARCHING_NETWORK;
            

            // vTaskDelay(pdMS_TO_TICKS(250));
            continue;
        }

        if (!last_was_connected) {
            last_was_connected = true;
            Serial.printf("Device connected to wifi network \"%s\" with ip: ", ssid);
            Serial.println(WiFi.localIP());

            current_network_state = DeviceState::NONE;
        }

        // ====================================================================
        //                              Streaming
        // ====================================================================
        //ma_http_audio::set_ap_active(local_ap_active);
        // ma_bt_audio::set_ap_active(local_ap_active);

        // ====================================================================
        //                              Control Mode Update
        // ====================================================================
        if (strcmp(control_mode, "mqtt") == 0) {
            unsigned long now = millis();

            if (last_check_client_disconnected) {
                if (now - last_client_connecting_check < Config::NETWORK_MQTT_SEARCH_INTERVAL) {
                    // Wait until interval elapses before trying again
                } else {
                    last_client_connecting_check = now;
                    if (client.connect("ESP32Client", mqtt_user, mqtt_pass)) {
                        last_check_client_disconnected = false;
                        Serial.println("MQTT client connected!!");
                    }
                }
            } else if (!client.connected()) {
                last_client_connecting_check = now;
                if (client.connect("ESP32Client", mqtt_user, mqtt_pass)) {
                    last_check_client_disconnected = false;
                    Serial.println("MQTT client connected!!");
                } else {
                    last_check_client_disconnected = true;
                    Serial.printf("Searching MQTT client with user \"%s\" on host: %s:%d\n",
                                  mqtt_user, mqtt_server, mqtt_port);

                    current_network_state = DeviceState::NETWORK_HOMEASSISTANT_SEARCHING;
                }
            } else {
                client.loop();
            }
        } else if (strcmp(control_mode, "spotify") == 0) {
            processSpotifyQueue();
        }

        if (strcmp(stream_mode, "bluetooth") == 0) { 
            bt_audio_task();
        }

        vTaskDelay(pdMS_TO_TICKS(1));
    }
}
// void mqttBegin() {
    
//     client(wifi_client), server(80) {
//     strlcpy(ssid, default_ssid, sizeof(ssid));
//     strlcpy(password, default_password, sizeof(password));
//     strlcpy(mqtt_server, default_mqtt_server, sizeof(mqtt_server));
//     mqtt_port = default_mqtt_port;
//     strlcpy(mqtt_user, default_mqtt_user, sizeof(mqtt_user));
//     strlcpy(mqtt_pass, default_mqtt_pass, sizeof(mqtt_pass));
//     strlcpy(device_id, default_device_id, sizeof(device_id));
//     strlcpy(device_name, default_device_name, sizeof(device_name));
// }
// }
static void mqttCallback(char* topic, byte* payload, unsigned int length) {
    String message;
    for (unsigned int i = 0; i < length; i++) {
        message += (char)payload[i];
    }
    Serial.println(topic);
    if (String(topic) == "home/esp32/test") {
        Serial.println(message);
    }
}
void begin(uint32_t stack_words, UBaseType_t priority, BaseType_t core) {
    getNetworkData(
        ssid, password, mqtt_server, mqtt_port, mqtt_user, mqtt_pass,
        device_id, device_name, control_mode, stream_mode,
        spotify_client_id, spotify_client_secret, spotify_refresh_token, http_streaming_server
    );
    if (strcmp(stream_mode, "bluetooth") != 0) {
        WiFi.mode(WIFI_STA);
        WiFi.begin(ssid, password);
        WiFi.setSleep(false);


        if (strcmp(control_mode, "mqtt") == 0) {
            client.setServer(mqtt_server, mqtt_port);
            client.setCallback(mqttCallback);

            client.subscribe(Config::NETWORK_MQTT_TOPIC_RECIEVE);
        }
        if (strcmp(control_mode, "spotify") == 0) {
            spotify_tls_client.setInsecure();
        }
    } else {
        Serial.println("Bluetooth streaming mode");
        begin_bt();

        // ma_bt_audio::begin(device_name);
        // ma_bt_audio::set_volume_percent(static_cast<int>(Config::AUDIO_BT_DEFAULT_VOLUME * 100.0f));
    }


    xTaskCreatePinnedToCore(
        network_task,
        "ma_network",
        stack_words,
        nullptr,
        priority,
        &networkingHandle,
        core
    );
}
void configure_i2s(uint32_t sample_rate) {
    i2s.end();
    auto cfg = i2s.defaultConfig(audio_tools::TX_MODE);
    cfg.pin_bck = Pins::I2S_BCLK;
    cfg.pin_ws = Pins::I2S_LRC;
    cfg.pin_data = Pins::I2S_DOUT;
    cfg.sample_rate = sample_rate;
    cfg.channels = Config::AUDIO_CHANNELS;
    cfg.bits_per_sample = Config::AUDIO_BITS_PER_SAMPLE;
    cfg.buffer_size = Config::AUDIO_I2S_BUF_SIZE;
    cfg.buffer_count = Config::AUDIO_I2S_BUF_COUNT;
    i2s.begin(cfg);
}

void flush_ringbuf() {
    if (s_ringbuf == nullptr) return;
    size_t item_size = 0;
    while (true) {
        void* item = xRingbufferReceiveUpTo(
            s_ringbuf, &item_size, 0, Config::AUDIO_BT_JITTER_BUF_BYTES
        );
        if (item == nullptr) break;
        vRingbufferReturnItem(s_ringbuf, item);
    }
}

}