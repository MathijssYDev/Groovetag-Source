#include "networking.h"
namespace Networking { 


void handleRedirectToPortal() {
    String url = String("http://") + WiFi.softAPIP().toString() + "/";
    server.sendHeader("Location", url, true);
    server.send(302, "text/plain", "");
}

bool startConfigAP(const char* ap_ssid, const char* ap_password) {

    // if (bluetooth_used) {
    //     bluetooth_used = false;
    //     ma_bt_audio::shutdown();
    // }

    if (WiFi.status() == WL_CONNECTED) WiFi.disconnect();

    WiFi.mode(WIFI_AP_STA);

    bool ok = false;
    if (ap_password && strlen(ap_password) >= 8) {
        ok = WiFi.softAP(ap_ssid, ap_password);
    } else {
        ok = WiFi.softAP(ap_ssid);
    }

    if (!ok) {
        Serial.println("Failed to start Config AP");
        WiFi.mode(WIFI_STA);

        return false;
    }

    IPAddress ap_ip = WiFi.softAPIP();
    dnsServer.setErrorReplyCode(DNSReplyCode::NoError);
    dnsServer.start(Config::NETWORK_DNS_PORT, "*", ap_ip);

    server.on("/", HTTP_GET, []() { handleRoot(); });
    server.on("/save", HTTP_POST, []() { handleSave(); });
    server.onNotFound([]() { handleRedirectToPortal(); });
    server.begin();


    setNetworkState(DeviceState::HOSTING_HOTSPOT);
    Serial.printf("Config AP '%s' started. Portal IP: %s\n", ap_ssid, ap_ip.toString().c_str());
    return true;
}
void handleRoot() {
    String html = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Device Setup</title>
<style>
body{font-family:sans-serif;max-width:440px;margin:24px auto;padding:0 16px}
label{display:block;margin-top:12px;font-weight:600}
input,select{width:100%;padding:8px;margin-top:4px;box-sizing:border-box}
button{margin-top:18px;padding:10px 16px;width:100%;font-size:16px;cursor:pointer}
</style>
</head>
<body>
<h2>Network, Control &amp; Streaming Config</h2>
<form method="POST" action="/save">
<label>Wi-Fi SSID<input name="ssid" maxlength="255" value=")rawliteral" + htmlEscape(ssid) + R"rawliteral(" required></label>
<label>Wi-Fi Password<input name="password" type="password" maxlength="255" value=")rawliteral" + htmlEscape(password) + R"rawliteral("></label>

<label>Control Mode
<select name="control_mode">
  <option value="mqtt")rawliteral" + selectedAttr(control_mode, "mqtt") + R"rawliteral(>Home Assistant (MQTT)</option>
  <option value="spotify")rawliteral" + selectedAttr(control_mode, "spotify") + R"rawliteral(>Spotify (Direct)</option>
</select>
</label>

<label>Streaming Mode
<select name="stream_mode">
  <option value="disabled")rawliteral" + selectedAttr(stream_mode, "disabled") + R"rawliteral(>Disabled</option>
  <option value="http")rawliteral" + selectedAttr(stream_mode, "http") + R"rawliteral(>HTTP</option>
  <option value="spotify")rawliteral" + selectedAttr(stream_mode, "spotify") + R"rawliteral(>Spotify (Direct)</option>
  <option value="bluetooth")rawliteral" + selectedAttr(stream_mode, "bluetooth") + R"rawliteral(>Bluetooth</option>
</select>
</label>

<label>HTTP Streaming server<input name="http_streaming_server" maxlength="256" value=")rawliteral" + htmlEscape(http_streaming_server) + R"rawliteral(" required></label>
<label>MQTT Server<input name="mqtt_server" maxlength="15" value=")rawliteral" + htmlEscape(mqtt_server) + R"rawliteral(" required></label>
<label>MQTT Port<input name="mqtt_port" type="number" min="1" max="65535" value=")rawliteral" + String(mqtt_port) + R"rawliteral(" required></label>
<label>MQTT User<input name="mqtt_user" maxlength="127" value=")rawliteral" + htmlEscape(mqtt_user) + R"rawliteral("></label>
<label>MQTT Password<input name="mqtt_pass" type="password" maxlength="127" value=")rawliteral" + htmlEscape(mqtt_pass) + R"rawliteral("></label>

<label>Spotify Client ID<input name="spotify_client_id" maxlength="127" value=")rawliteral" + htmlEscape(spotify_client_id) + R"rawliteral("></label>
<label>Spotify Client Secret<input name="spotify_client_secret" type="password" maxlength="127" value=")rawliteral" + htmlEscape(spotify_client_secret) + R"rawliteral("></label>
<label>Spotify Refresh Token<input name="spotify_refresh_token" type="password" maxlength="511" value=")rawliteral" + htmlEscape(spotify_refresh_token) + R"rawliteral("></label>

<label>Device ID<input name="device_id" maxlength="127" value=")rawliteral" + htmlEscape(device_id) + R"rawliteral(" required></label>
<label>Device Name<input name="device_name" maxlength="127" value=")rawliteral" + htmlEscape(device_name) + R"rawliteral(" required></label>
<button type="submit">Confirm &amp; Close AP</button>
</form>
</body>
</html>
)rawliteral";

    server.send(200, "text/html", html);
}
void handleSave() {
    if (server.hasArg("ssid"))                  strlcpy(ssid, server.arg("ssid").c_str(), sizeof(ssid));
    if (server.hasArg("password"))              strlcpy(password, server.arg("password").c_str(), sizeof(password));
    if (server.hasArg("control_mode"))          strlcpy(control_mode, server.arg("control_mode").c_str(), sizeof(control_mode));
    if (server.hasArg("stream_mode"))           strlcpy(stream_mode, server.arg("stream_mode").c_str(), sizeof(stream_mode));
    if (server.hasArg("mqtt_server"))           strlcpy(mqtt_server, server.arg("mqtt_server").c_str(), sizeof(mqtt_server));
    if (server.hasArg("mqtt_port"))             mqtt_port = (int16_t)server.arg("mqtt_port").toInt();
    if (server.hasArg("mqtt_user"))             strlcpy(mqtt_user, server.arg("mqtt_user").c_str(), sizeof(mqtt_user));
    if (server.hasArg("mqtt_pass"))             strlcpy(mqtt_pass, server.arg("mqtt_pass").c_str(), sizeof(mqtt_pass));
    if (server.hasArg("spotify_client_id"))     strlcpy(spotify_client_id, server.arg("spotify_client_id").c_str(), sizeof(spotify_client_id));
    if (server.hasArg("spotify_client_secret")) strlcpy(spotify_client_secret, server.arg("spotify_client_secret").c_str(), sizeof(spotify_client_secret));
    if (server.hasArg("spotify_refresh_token")) strlcpy(spotify_refresh_token, server.arg("spotify_refresh_token").c_str(), sizeof(spotify_refresh_token));
    if (server.hasArg("device_id"))             strlcpy(device_id, server.arg("device_id").c_str(), sizeof(device_id));
    if (server.hasArg("device_name"))           strlcpy(device_name, server.arg("device_name").c_str(), sizeof(device_name));
    if (server.hasArg("http_streaming_server")) strlcpy(http_streaming_server, server.arg("http_streaming_server").c_str(), sizeof(http_streaming_server));

    Serial.print("Setting streammode to:");
    Serial.println(stream_mode);
    setNetworkData(
        ssid, password, mqtt_server, mqtt_port, mqtt_user, mqtt_pass,
        device_id, device_name, control_mode, stream_mode,
        spotify_client_id, spotify_client_secret, spotify_refresh_token, http_streaming_server
    );

    server.send(200, "text/html",
                "<!DOCTYPE html><html><body><h3>Saved. Closing Access Point...</h3></body></html>");
}

void setNetworkState(DeviceState state) {
    current_network_state = state;
}
static String selectedAttr(const char* current, const char* option) {
    return (current && strcmp(current, option) == 0) ? " selected" : "";
}
static String htmlEscape(const char* input) {
    String s(input ? input : "");
    s.replace("&", "&amp;");
    s.replace("\"", "&quot;");
    s.replace("<", "&lt;");
    s.replace(">", "&gt;");
    return s;
}
}