#include "flash.h"
#include <string.h>

namespace {
constexpr size_t ADDR_SSID                  = 0;     // 256 bytes
constexpr size_t LEN_SSID                   = 256;
constexpr size_t ADDR_PASSWORD              = 256;   // 256 bytes
constexpr size_t LEN_PASSWORD               = 256;
constexpr size_t ADDR_MQTT_SERVER           = 512;   // 16 bytes
constexpr size_t LEN_MQTT_SERVER            = 16;
constexpr size_t ADDR_MQTT_PORT             = 528;   // 2 bytes
constexpr size_t ADDR_MQTT_USER             = 530;   // 128 bytes
constexpr size_t LEN_MQTT_USER              = 128;
constexpr size_t ADDR_MQTT_PASS             = 658;   // 128 bytes
constexpr size_t LEN_MQTT_PASS              = 128;
constexpr size_t ADDR_DEVICE_ID             = 786;   // 128 bytes
constexpr size_t LEN_DEVICE_ID              = 128;
constexpr size_t ADDR_DEVICE_NAME           = 914;   // 128 bytes
constexpr size_t LEN_DEVICE_NAME            = 128;

constexpr size_t ADDR_CONTROL_MODE          = 1042;  // 16 bytes
constexpr size_t LEN_CONTROL_MODE           = 16;
constexpr size_t ADDR_STREAM_MODE           = 1058;  // 16 bytes
constexpr size_t LEN_STREAM_MODE            = 16;
constexpr size_t ADDR_SPOTIFY_CLIENT_ID     = 1074;  // 128 bytes
constexpr size_t LEN_SPOTIFY_CLIENT_ID      = 128;
constexpr size_t ADDR_SPOTIFY_CLIENT_SECRET = 1202;  // 128 bytes
constexpr size_t LEN_SPOTIFY_CLIENT_SECRET  = 128;
constexpr size_t ADDR_SPOTIFY_REFRESH_TOKEN = 1330;  // 512 bytes (ends at 1842)
constexpr size_t LEN_SPOTIFY_REFRESH_TOKEN  = 512;
constexpr size_t ADDR_STEAMING_SERVER       = 1842;
constexpr size_t LEN_STEAMING_SERVER       = 256;
//http_streaming_server

void writeBoundedString(size_t addr, size_t maxLen, const char* value) {
    const char* safeVal = value ? value : "";
    if (strlen(safeVal) < maxLen) {
        EEPROM.writeString(addr, safeVal);
    } else {
        char buf[512];
        size_t copyLen = (maxLen - 1 < sizeof(buf) - 1) ? (maxLen - 1) : (sizeof(buf) - 1);
        strlcpy(buf, safeVal, copyLen + 1);
        EEPROM.writeString(addr, buf);
    }
}
} // namespace

void flashBegin() {
    EEPROM.begin(Config::EEPROM_SIZE);
}

void setNetworkData(
    char* ssid,
    char* password,
    char* mqtt_server,
    int16_t mqtt_port,
    char* mqtt_user,
    char* mqtt_pass,
    char* device_id,
    char* device_name,
    const char* control_mode,
    const char* stream_mode,
    const char* spotify_client_id,
    const char* spotify_client_secret,
    const char* spotify_refresh_token,
    const char* http_streaming_server
) {
    Serial.printf("writing SSID: %s\n", ssid ? ssid : "");

    writeBoundedString(ADDR_SSID, LEN_SSID, ssid);
    writeBoundedString(ADDR_PASSWORD, LEN_PASSWORD, password);
    writeBoundedString(ADDR_MQTT_SERVER, LEN_MQTT_SERVER, mqtt_server);
    EEPROM.writeShort(ADDR_MQTT_PORT, mqtt_port);
    writeBoundedString(ADDR_MQTT_USER, LEN_MQTT_USER, mqtt_user);
    writeBoundedString(ADDR_MQTT_PASS, LEN_MQTT_PASS, mqtt_pass);
    writeBoundedString(ADDR_DEVICE_ID, LEN_DEVICE_ID, device_id);
    writeBoundedString(ADDR_DEVICE_NAME, LEN_DEVICE_NAME, device_name);

    writeBoundedString(ADDR_CONTROL_MODE, LEN_CONTROL_MODE, control_mode);
    writeBoundedString(ADDR_STREAM_MODE, LEN_STREAM_MODE, stream_mode);
    writeBoundedString(ADDR_SPOTIFY_CLIENT_ID, LEN_SPOTIFY_CLIENT_ID, spotify_client_id);
    writeBoundedString(ADDR_SPOTIFY_CLIENT_SECRET, LEN_SPOTIFY_CLIENT_SECRET, spotify_client_secret);
    writeBoundedString(ADDR_SPOTIFY_REFRESH_TOKEN, LEN_SPOTIFY_REFRESH_TOKEN, spotify_refresh_token);

    writeBoundedString(ADDR_STEAMING_SERVER, LEN_STEAMING_SERVER, http_streaming_server);

    Serial.printf("wrote SSID: %s\n", ssid ? ssid : "");

    if (!EEPROM.commit()) {
        Serial.println("Error: EEPROM.commit() failed");
    }
}

void getNetworkData(
    char* ssid,
    char* password,
    char* mqtt_server,
    int16_t& mqtt_port,
    char* mqtt_user,
    char* mqtt_pass,
    char* device_id,
    char* device_name,
    char* control_mode,
    char* stream_mode,
    char* spotify_client_id,
    char* spotify_client_secret,
    char* spotify_refresh_token,
    char* http_streaming_server
) {
    EEPROM.readString(ADDR_SSID, ssid, LEN_SSID);
    EEPROM.readString(ADDR_PASSWORD, password, LEN_PASSWORD);
    EEPROM.readString(ADDR_MQTT_SERVER, mqtt_server, LEN_MQTT_SERVER);
    mqtt_port = EEPROM.readShort(ADDR_MQTT_PORT);
    EEPROM.readString(ADDR_MQTT_USER, mqtt_user, LEN_MQTT_USER);
    EEPROM.readString(ADDR_MQTT_PASS, mqtt_pass, LEN_MQTT_PASS);
    EEPROM.readString(ADDR_DEVICE_ID, device_id, LEN_DEVICE_ID);
    EEPROM.readString(ADDR_DEVICE_NAME, device_name, LEN_DEVICE_NAME);

    EEPROM.readString(ADDR_CONTROL_MODE, control_mode, LEN_CONTROL_MODE);
    EEPROM.readString(ADDR_STREAM_MODE, stream_mode, LEN_STREAM_MODE);
    EEPROM.readString(ADDR_SPOTIFY_CLIENT_ID, spotify_client_id, LEN_SPOTIFY_CLIENT_ID);
    EEPROM.readString(ADDR_SPOTIFY_CLIENT_SECRET, spotify_client_secret, LEN_SPOTIFY_CLIENT_SECRET);
    EEPROM.readString(ADDR_SPOTIFY_REFRESH_TOKEN, spotify_refresh_token, LEN_SPOTIFY_REFRESH_TOKEN);
    EEPROM.readString(ADDR_STEAMING_SERVER, http_streaming_server, LEN_STEAMING_SERVER);

    if (control_mode[0] == '\0') strlcpy(control_mode, "mqtt", LEN_CONTROL_MODE);
    if (stream_mode[0] == '\0')  strlcpy(stream_mode, "disabled", LEN_STREAM_MODE);

    Serial.printf("read SSID: %s\n", ssid);
}