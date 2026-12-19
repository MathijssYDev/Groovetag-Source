#include <Arduino.h>
#include "config.h"
#include <EEPROM.h>

void flashBegin();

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
);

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
);