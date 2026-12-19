#include "led.h"
#include <cmath>

namespace {
Adafruit_NeoPixel strip(Config::LED_COUNT, Pins::LED, NEO_GRB + NEO_KHZ800);

DeviceState currentState = DeviceState::STARTING;
unsigned long stateStartMs = 0;
unsigned long lastRenderMs = 0;

// RGB triplets for idle and playing palettes (defaulting to clean warm/cool palettes)
uint8_t idlePalette[3][3] = {
    {0, 120, 255},   // Azure
    {0, 220, 180},   // Teal
    {90, 60, 255}    // Indigo
};

uint8_t playingPalette[3][3] = {
    {255, 80, 0},    // Warm amber-orange
    {255, 0, 120},   // Magenta
    {255, 200, 20}   // Gold
};

uint32_t scaleColor(uint8_t r, uint8_t g, uint8_t b, float brightness) {
    if (brightness < 0.0f) brightness = 0.0f;
    if (brightness > 1.0f) brightness = 1.0f;
    return strip.Color(
        static_cast<uint8_t>(r * brightness),
        static_cast<uint8_t>(g * brightness),
        static_cast<uint8_t>(b * brightness)
    );
}

uint32_t samplePalette(const uint8_t pal[3][3], float pos, float brightness) {
    // Wrap pos into [0.0, 3.0)
    pos = fmodf(pos, 3.0f);
    if (pos < 0.0f) pos += 3.0f;

    int idxA = static_cast<int>(pos) % 3;
    int idxB = (idxA + 1) % 3;
    float t = pos - static_cast<int>(pos);

    uint8_t r = static_cast<uint8_t>(pal[idxA][0] * (1.0f - t) + pal[idxB][0] * t);
    uint8_t g = static_cast<uint8_t>(pal[idxA][1] * (1.0f - t) + pal[idxB][1] * t);
    uint8_t b = static_cast<uint8_t>(pal[idxA][2] * (1.0f - t) + pal[idxB][2] * t);
    return scaleColor(r, g, b, brightness);
}

// Helper for the "circle pulse" pattern used by network & Home Assistant search
void renderCirclePulse(unsigned long now, uint8_t r, uint8_t g, uint8_t b, float speedHz) {
    const int n = Config::LED_COUNT;
    if (n <= 0) return;

    float phase = fmodf((now / 1000.0f) * speedHz, 1.0f);
    float centerIdx = phase * n;

    for (int i = 0; i < n; ++i) {
        // Shortest circular distance around the strip
        float dist = fabsf(i - centerIdx);
        if (dist > n * 0.5f) dist = n - dist;

        float width = max(1.5f, n * 0.16f);
        float intensity = 0.12f; // Subtle base glow
        if (dist < width) {
            float pulse = cosf((dist / width) * (PI * 0.5f));
            intensity += 0.88f * (pulse * pulse);
        }
        strip.setPixelColor(i, scaleColor(r, g, b, intensity));
    }
}

// Helper for center-to-edge pulse (used by HOSTING_HOTSPOT)
void renderCenterOutPulse(unsigned long now, uint8_t r, uint8_t g, uint8_t b, float periodSec) {
    const int n = Config::LED_COUNT;
    if (n <= 0) return;

    float halfLen = max(1.0f, (n - 1) * 0.5f);
    float progress = fmodf((now / 1000.0f) / periodSec, 1.0f);
    float waveFront = progress * (halfLen + 2.0f);

    for (int i = 0; i < n; ++i) {
        float distFromCenter = fabsf(i - halfLen);
        float delta = fabsf(distFromCenter - waveFront);
        float band = max(0.0f, 1.0f - (delta / 2.2f));
        float level = 0.10f + 0.90f * (band * band);
        strip.setPixelColor(i, scaleColor(r, g, b, level));
    }
}
float clamp01(float x) {
    if (x < 0.0f) return 0.0f;
    if (x > 1.0f) return 1.0f;
    return x;
}



void renderStarting(float elapsedSec, unsigned long now) {
    const int n = Config::LED_COUNT;
    if (n <= 0) return;

    const float halfLen = (n - 1) * 0.5f;
    const float duration = 1.1f;
    const float featherWidth = 2.5f;

    float progress = clamp01(elapsedSec / duration);

    // Smooth ease-in-out
    float eased = progress * progress * (3.0f - 2.0f * progress);

    // Expand from center towards both ends
    float frontRadius = eased * (halfLen + featherWidth);
    float flowPhase = (now / 1000.0f) * 2.0f;

    for (int i = 0; i < n; ++i) {
        float dist = fabsf(i - halfLen);

        // Soft expanding edge
        float fade = clamp01(
            (frontRadius - dist) / featherWidth
        );

        fade = fade * fade * (3.0f - 2.0f * fade);

        // Subtle brightness variation
        float flow = 0.75f + 0.25f *
            (0.5f + 0.5f * sinf(dist * 0.55f - flowPhase));

        strip.setPixelColor(
            i, scaleColor(255, 255, 255, fade * flow)
        );
    }
}


void renderStopping(float elapsedSec, unsigned long now) {
    const int n = Config::LED_COUNT;
    if (n <= 0) return;

    const float halfLen = (n - 1) * 0.5f;
    const float duration = 1.1f;
    const float featherWidth = 2.5f;

    float progress = clamp01(elapsedSec / duration);

    // Smooth ease-in-out
    float eased = progress * progress * (3.0f - 2.0f * progress);

    // Contract towards center
    float activeRadius = (1.0f - eased) *
        (halfLen + featherWidth);

    float flowPhase = (now / 1000.0f) * 1.6f;

    for (int i = 0; i < n; ++i) {
        float dist = fabsf(i - halfLen);

        // Soft contracting edge
        float fade = clamp01(
            (activeRadius - dist) / featherWidth
        );

        fade = fade * fade * (3.0f - 2.0f * fade);

        float flow = 0.75f + 0.25f *
            (0.5f + 0.5f * sinf(dist * 0.55f + flowPhase));

        strip.setPixelColor(
            i, scaleColor(255, 255, 255, fade * flow)
        );
    }
}


void renderFlowyPalette(const uint8_t pal[3][3], unsigned long now, float speed, float waveScale) {
    const int n = Config::LED_COUNT;
    if (n <= 0) return;

    float t = (now / 1000.0f) * speed;
    for (int i = 0; i < n; ++i) {
        float pos = (i * waveScale) - t;
        float shimmer = 0.78f + 0.22f * sinf((i * 0.45f) + t * 1.4f);
        strip.setPixelColor(i, samplePalette(pal, pos, shimmer));
    }
}

void renderNetworkError(unsigned long now) {
    const int n = Config::LED_COUNT;
    if (n <= 0) return;

    float t = now / 1000.0f;
    for (int i = 0; i < n; ++i) {
        // Alternating / pulsing crimson-red alert wave
        float wave = 0.5f + 0.5f * sinf(t * 6.5f + (i * 0.5f));
        float redLevel = 0.15f + 0.85f * (wave * wave);
        uint8_t accentGreen = static_cast<uint8_t>(25.0f * (wave * wave));
        strip.setPixelColor(i, scaleColor(255, accentGreen, 0, redLevel));
    }
}
} // namespace

void Led::begin() {
    static bool initialized = false;
    if (!initialized) {
        strip.begin();
        strip.setBrightness(70);
        initialized = true;
    }
    strip.clear();
    strip.show();
    stateStartMs = millis();
    lastRenderMs = millis();

    currentState = DeviceState::STARTING;
}

void Led::setState(DeviceState state) {
    if (currentState == state) return;
    currentState = state;
    stateStartMs = millis();
}

void Led::setPalette(int8_t palette[]) {
    if (!palette) return;

    // Supports either a 3-color index array {idx0, idx1, idx2} or 9 raw RGB values
    // If values are 0..2, map to preset swatches; otherwise treat as 3 RGB triples
    static constexpr uint8_t swatches[6][3] = {
        {0, 140, 255},   // 0: Blue
        {0, 230, 150},   // 1: Mint/Teal
        {180, 60, 255},  // 2: Violet
        {255, 110, 0},   // 3: Orange
        {255, 30, 120},  // 4: Pink/Magenta
        {255, 210, 40}   // 5: Warm Gold
    };

    for (int c = 0; c < 3; ++c) {
        int val = palette[c];
        if (val >= 0 && val < 6) {
            idlePalette[c][0] = swatches[val][0];
            idlePalette[c][1] = swatches[val][1];
            idlePalette[c][2] = swatches[val][2];

            playingPalette[c][0] = swatches[(val + 3) % 6][0];
            playingPalette[c][1] = swatches[(val + 3) % 6][1];
            playingPalette[c][2] = swatches[(val + 3) % 6][2];
        }
    }
}

int8_t* Led::getPalette() {
    static int8_t activeIndices[3] = {0, 1, 2};
    return activeIndices;
}

void Led::update() {
    const unsigned long now = millis();
    // ~50 FPS update cap keeps CPU overhead low while staying smooth
    if (now - lastRenderMs < 20) return;
    lastRenderMs = now;

    const float elapsedSec = (now - stateStartMs) / 1000.0f;

    switch (currentState) {
        case DeviceState::STARTING:
            renderStarting(elapsedSec, now);
            break;

        case DeviceState::HOSTING_HOTSPOT:
            // Blue-cyan pulse from center out to edges
            renderCenterOutPulse(now, 255, 131, 217, 1.3f);
            break;

        case DeviceState::SEARCHING_NETWORK:
            // Circle pulse in amber/gold
            renderCirclePulse(now, 255, 255, 255, 1.1f);
            break;

        case DeviceState::NETWORK_HOMEASSISTANT_SEARCHING:
            // Same circle pulse pattern, distinct cyan-teal color
            renderCirclePulse(now, 0, 210, 220, 1.1f);
            break;

        case DeviceState::NETWORK_ERROR:
            renderNetworkError(now);
            break;

        case DeviceState::STOPPING:
            renderStopping(elapsedSec, now);
            break;

        case DeviceState::CONNECTED_IDLE:
            renderFlowyPalette(idlePalette, now, 0.85f, 0.14f);
            break;
        

        case DeviceState::CONNECTED_PLAYING:
            renderFlowyPalette(playingPalette, now, 1.75f, 0.22f);
            break;

        default:
            renderFlowyPalette(idlePalette, now, 0.85f, 0.14f);
            break;
    }

    strip.show();
}