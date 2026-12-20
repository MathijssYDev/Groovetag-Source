#include <Arduino.h>
#include "config.h"
#include <DNSServer.h>
#include <PubSubClient.h>
#include <WebServer.h>
#include "AudioTools.h"
#include "BluetoothA2DPSink.h"
#include <WiFi.h>
#include "flash.h"

#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <base64.h>


namespace Networking {
    char ssid[256];
    char password[256];
    char mqtt_server[16];
    int16_t mqtt_port;
    char mqtt_user[128];
    char mqtt_pass[128];
    char device_id[128];
    char device_name[128];

    char stream_mode[16];

    static char control_mode[16];
    static char stream_mode[16];
    static char spotify_client_id[128];
    static char spotify_client_secret[128];
    static char spotify_refresh_token[512];
    String spotify_access_token;

    unsigned long spotify_token_expires_at_ms = 0;

    static char http_streaming_server[256];

    WiFiClientSecure spotify_tls_client;

    DeviceState current_network_state;

    void publishGroovetagCommand(const char* cmd);
    void publishGroovetagCode(uint32_t code);

    void sendPause();
    void sendUnpause();
    void sendNext();
    void sendPrevious();
    void sendVolume(float volume);

    bool startConfigAP(const char* ap_ssid = "Groovetag-Setup", const char* ap_password = nullptr);
    void stopConfigAP();
    void stopWiFi();

    void reconnect();
    void applyNetworkSettings();
    void handleRoot();
    void handleSave();
    void handleRedirectToPortal();

    bool hasSpotifyReq();
    bool ensureSpotifyAccessToken();
    bool sendSpotifyPlayerRequest(const char* method, const char* pathWithQuery);

    void begin_bt(const char* device_name = Config::DEVICE_NAME);
    void bt_audio_task();

    void configure_i2s(uint32_t sample_rate);

    float current_volume;

    audio_tools::I2SStream i2s;
    BluetoothA2DPSink a2dp_sink;
    RingbufHandle_t s_ringbuf = nullptr;

    void begin(uint32_t stack_words = 6144, UBaseType_t priority = 3, BaseType_t core = 0);

    WiFiClient wifi_client;
    PubSubClient client;
    WebServer server;
    DNSServer dnsServer;

    TaskHandle_t networkingHandle;
}