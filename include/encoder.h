#pragma once

#include <Arduino.h>
#include "config.h"
#include "ESP32Encoder.h"

class Encoder {
    public:
        using ClickCallback = std::function<void()>;

        void onSingleClick(ClickCallback cb) { _onSingleClick = cb; }
        void onDoubleClick(ClickCallback cb) { _onDoubleClick = cb; }
        void onTripleClick(ClickCallback cb) { _onTripleClick = cb; }
        void onMultiClick(ClickCallback cb) { _onMultiClick = cb; }
        void onLongPress(ClickCallback cb) { _onLongPress = cb; }
        void onVolumeChange(ClickCallback cb) { _onVolumeChange = cb; }

        void begin();

        int getValue();
        void enabled(bool enabling =true);
        void update();

    private:
        ESP32Encoder encoder_;
        bool _enabled = false;
      
        bool isPressed();

        int clicks = 0;
        bool is_long_hold = false;
        bool last_was_press = false;
        long lastButtonChange;

        int previous_encoder_value;

        ClickCallback _onSingleClick = nullptr;
        ClickCallback _onDoubleClick = nullptr;
        ClickCallback _onTripleClick = nullptr;
        ClickCallback _onMultiClick = nullptr;
        ClickCallback _onLongPress = nullptr;
        ClickCallback _onVolumeChange = nullptr;
    


};