#include "encoder.h"

void Encoder::begin() {
    ESP32Encoder::useInternalWeakPullResistors = puType::up;
    pinMode(Pins::ENCODER_SW, INPUT_PULLUP);

    gpio_wakeup_enable(Pins::WAKEUP_PIN, GPIO_INTR_LOW_LEVEL);
    esp_sleep_enable_gpio_wakeup();
    
	encoder_.attachHalfQuad(Pins::ENCODER_A, Pins::ENCODER_B);

	encoder_.clearCount();
	Serial.println("Encoder Start = " + String((int32_t)encoder_.getCount()));
    
    lastButtonChange = millis();

}

int Encoder::getValue() {
    if (!_enabled) {
        Serial.println("Warning: Encoder counting halted"); 
        return 0;
    }

    int64_t raw = encoder_.getCount();

    if (raw < Config::ENCODER_MIN) {
        raw = Config::ENCODER_MIN;
        encoder_.setCount(raw);
    } else if (raw > Config::ENCODER_MAX) {
        raw = Config::ENCODER_MAX;
        encoder_.setCount(raw);
    }

    return static_cast<int>(raw);
    
}

void Encoder::enabled(bool enabling) {
    if (enabling) {
        _enabled=true; 
        encoder_.resumeCount();
        return;
    }

    _enabled=false; 
    encoder_.pauseCount();
}

int previous_encoder_value = 0;

void Encoder::update() {
    bool is_pressed = isPressed();
    unsigned long now = millis();

    // Debounce state transitions and track press/release timing
    if (is_pressed != last_was_press && (now - lastButtonChange) >= Config::BUTTON_DEBOUNCE_MS) {
        lastButtonChange = now;
        last_was_press = is_pressed;

        if (is_pressed) {
            is_long_hold = false;
        } else if (!is_long_hold) {
            clicks++;
        }
    }

    // Detect long hold while the button remains pressed
    if (last_was_press && !is_long_hold && (now - lastButtonChange) >= Config::BUTTON_LONG_HOLD_MS) {
        is_long_hold = true;
        clicks = 0;
        if (_onLongPress) _onLongPress();
    }

    if (getValue() != previous_encoder_value) {
        previous_encoder_value = getValue();
        if (_onVolumeChange) _onVolumeChange();
    }

    // Evaluate multi-clicks once released and the click gap expires
    if (!last_was_press && clicks > 0 && (now - lastButtonChange) >= Config::BUTTON_CLICK_TIMEOUT_MS) {
        switch (clicks) {
            case 1:
                if (_onSingleClick) _onSingleClick();
                break;
            case 2:
                if (_onDoubleClick) _onDoubleClick();
                break;
            case 3:
                if (_onTripleClick) _onTripleClick();
                break;
            default:
                if (_onMultiClick) _onMultiClick();
                break;
        }
        clicks = 0;
    }
}

bool Encoder::isPressed() {
    return digitalRead(Pins::ENCODER_SW) == LOW;
}