#include "networking.h"
namespace Networking { 
constexpr size_t SPOTIFY_QUEUE_SIZE = 8;
// String spotify_access_token;

bool ensureSpotifyAccessToken() {
    if (spotify_access_token.length() > 0 && millis() < spotify_token_expires_at_ms) {
        return true;
    }
    if (spotify_client_id[0] == '\0' || spotify_client_secret[0] == '\0' || spotify_refresh_token[0] == '\0') {
        Serial.println("[Spotify] Missing client ID, secret, or refresh token");
        return false;
    }

    HTTPClient https;
    https.setTimeout(1500);
    if (!https.begin(spotify_tls_client, "https://accounts.spotify.com/api/token")) {
        Serial.println("[Spotify] Failed to begin token request");
        return false;
    }

    String creds = String(spotify_client_id) + ":" + String(spotify_client_secret);
    https.addHeader("Authorization", "Basic " + base64::encode(creds));
    https.addHeader("Content-Type", "application/x-www-form-urlencoded");

    String body = "grant_type=refresh_token&refresh_token=" + String(spotify_refresh_token);
    int code = https.POST(body);
    if (code != 200) {
        Serial.printf("[Spotify] Token refresh failed (HTTP %d)\n", code);
        https.end();
        return false;
    }

    String payload = https.getString();
    https.end();

    int keyIdx = payload.indexOf("\"access_token\"");
    if (keyIdx < 0) return false;
    int colonIdx = payload.indexOf(':', keyIdx);
    int q1 = payload.indexOf('"', colonIdx + 1);
    int q2 = payload.indexOf('"', q1 + 1);
    if (q1 < 0 || q2 < 0) return false;

    spotify_access_token = payload.substring(q1 + 1, q2);

    int expIdx = payload.indexOf("\"expires_in\"");
    unsigned long expiresInSec = 3600;
    if (expIdx >= 0) {
        int expColon = payload.indexOf(':', expIdx);
        if (expColon >= 0) {
            long parsedSec = payload.substring(expColon + 1).toInt();
            if (parsedSec > 120) expiresInSec = static_cast<unsigned long>(parsedSec);
        }
    }
    spotify_token_expires_at_ms = millis() + (expiresInSec - 60) * 1000UL;

    int rtIdx = payload.indexOf("\"refresh_token\"");
    if (rtIdx >= 0) {
        int rtColon = payload.indexOf(':', rtIdx);
        int rq1 = payload.indexOf('"', rtColon + 1);
        int rq2 = payload.indexOf('"', rq1 + 1);
        if (rq1 >= 0 && rq2 >= 0) {
            String newRt = payload.substring(rq1 + 1, rq2);
            if (newRt.length() > 0 && newRt.length() < sizeof(spotify_refresh_token)) {
                strlcpy(spotify_refresh_token, newRt.c_str(), sizeof(spotify_refresh_token));
                setNetworkData(
                    ssid, password, mqtt_server, mqtt_port, mqtt_user, mqtt_pass,
                    device_id, device_name, control_mode, stream_mode,
                    spotify_client_id, spotify_client_secret, spotify_refresh_token, http_streaming_server
                );
            }
        }
    }

    return true;
}

struct QueuedSpotifyReq {
    bool active = false;
    char method[8];
    char path[96];
    unsigned long enqueued_ms = 0;
};

QueuedSpotifyReq spotify_queue[SPOTIFY_QUEUE_SIZE];
size_t sq_head = 0;
size_t sq_tail = 0;
size_t sq_count = 0;

int last_spotify_http_code = 0;
unsigned long last_spotify_response_ms = 0;

void processSpotifyQueue() {
    if (!hasSpotifyReq() || WiFi.status() != WL_CONNECTED) return;

    QueuedSpotifyReq req;
    if (!popSpotifyReq(req)) return;

    if (!ensureSpotifyAccessToken()) {
        last_spotify_http_code = -1;
        last_spotify_response_ms = millis();
        return;
    }

    String url = String("https://api.spotify.com") + req.path;

    for (int attempt = 0; attempt < 2; attempt++) {
        HTTPClient https;
        https.setReuse(true);
        https.setTimeout(1200);
        if (!https.begin(spotify_tls_client, url)) {
            spotify_tls_client.stop();
            continue;
        }

        https.addHeader("Authorization", "Bearer " + spotify_access_token);
        https.addHeader("Content-Length", "0");

        int code = https.sendRequest(req.method, "");
        String respBody = (code > 0) ? https.getString() : String();
        https.end();

        last_spotify_http_code = code;
        last_spotify_response_ms = millis();

        if (code > 0) {
            Serial.printf("[Spotify] %s %s -> HTTP %d (%lu ms)\n",
                          req.method, req.path, code, millis() - req.enqueued_ms);
            if (code == 401 && attempt == 0) {
                spotify_access_token = "";
                ensureSpotifyAccessToken();
                continue;
            }
            if (respBody.length() > 0 && code >= 400) {
                Serial.printf("[Spotify] Error body: %s\n", respBody.c_str());
            }
            return;
        }

        spotify_tls_client.stop();
    }

    Serial.printf("[Spotify] %s %s -> failed after retry\n", req.method, req.path);
}
bool pushSpotifyReq(const char* method, const char* pathWithQuery) {
    if (method == nullptr || pathWithQuery == nullptr) return false;
    if (sq_count >= SPOTIFY_QUEUE_SIZE) {
        sq_head = (sq_head + 1) % SPOTIFY_QUEUE_SIZE;
        sq_count--;
    }
    QueuedSpotifyReq& slot = spotify_queue[sq_tail];
    slot.active = true;
    strlcpy(slot.method, method, sizeof(slot.method));
    strlcpy(slot.path, pathWithQuery, sizeof(slot.path));
    slot.enqueued_ms = millis();
    sq_tail = (sq_tail + 1) % SPOTIFY_QUEUE_SIZE;
    sq_count++;
    return true;
}

bool popSpotifyReq(QueuedSpotifyReq& out) {;
    if (sq_count == 0) {
        return false;
    }
    out = spotify_queue[sq_head];
    spotify_queue[sq_head].active = false;
    sq_head = (sq_head + 1) % SPOTIFY_QUEUE_SIZE;
    sq_count--;
    return true;
}

bool hasSpotifyReq() {
    bool has = (sq_count > 0);

    return has;
}
}