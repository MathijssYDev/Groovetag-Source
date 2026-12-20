
#include "config.h"
#include <cstring>
#include <Arduino.h>
#include "networking.h"

namespace Networking {
 

bool bt_muted = false;
volatile uint32_t s_pending_sample_rate = 0;
int32_t s_gain_q15 = static_cast<int32_t>(
    Config::AUDIO_DEFAULT_VOLUME * static_cast<float>(Config::AUDIO_GAIN_UNITY_Q15) + 0.5f
);

inline int set_bt_volume(float vol) {
    if (vol <= 0.0f) return 0;
    if (vol >= 1.0f) return Config::AUDIO_GAIN_UNITY_Q15;
    int q15 = static_cast<int>(
        vol * static_cast<float>(Config::AUDIO_GAIN_UNITY_Q15) + 0.5f
    );
    if (q15 < 0) q15 = 0;
    if (q15 > Config::AUDIO_GAIN_UNITY_Q15) q15 = Config::AUDIO_GAIN_UNITY_Q15;
    return q15;
}
void bt_audio_task() {

    uint8_t work_buf[Config::AUDIO_WORK_BUF_SIZE];
    bool prebuffered = false;
    uint32_t current_rate = Config::AUDIO_SAMPLE_RATE;

    for (;;) {


        // if (ctrl.pending_sample_rate != 0 && ctrl.pending_sample_rate != current_rate) {
        //     current_rate = ctrl.pending_sample_rate;
        //     configure_i2s(current_rate);
        //     // flush_ringbuf();
        //     prebuffered = false;
        // }

        // if (!ctrl.enabled || ctrl.ap_active) {
        //     // flush_ringbuf();
        //     prebuffered = false;
        //     vTaskDelay(pdMS_TO_TICKS(50));
        //     continue;
        // }

        size_t buffered_bytes =
            Config::AUDIO_BT_JITTER_BUF_BYTES - xRingbufferGetCurFreeSize(s_ringbuf);

        if (!prebuffered) {
            if (buffered_bytes >= Config::AUDIO_BT_PREBUFFER_THRESHOLD) {
                prebuffered = true;
            } else {
                vTaskDelay(pdMS_TO_TICKS(5));
                continue;
            }
        }

        size_t i2s_free = i2s.availableForWrite();
        if (i2s_free > 0) {
            size_t want = (i2s_free > sizeof(work_buf)) ? sizeof(work_buf) : i2s_free;
            want = frame_align_bytes(want);
            if (want > 0) {
                size_t rx_len = 0;
                void* item = xRingbufferReceiveUpTo(s_ringbuf, &rx_len, 0, want);
                if (item != nullptr) {
                    size_t playable = frame_align_bytes(rx_len);
                    if (playable > 0) {
                        memcpy(work_buf, item, playable);
                        apply_gain_inplace(work_buf, playable, s_gain_q15);
                        i2s.write(work_buf, playable);
                    }
                    vRingbufferReturnItem(s_ringbuf, item);
                } else if (buffered_bytes == 0) {
                    prebuffered = false;
                }
            }
        }

        if (i2s_free == 0) {
            vTaskDelay(pdMS_TO_TICKS(2));
        } else {
            taskYIELD();
        }
    }
}
void apply_gain_inplace(uint8_t* data, size_t len, int32_t gain_q15) {
    int16_t* samples = reinterpret_cast<int16_t*>(data);
    size_t count = len / sizeof(int16_t);

    if (gain_q15 <= 0) {
        memset(data, 0, len);
        return;
    }

    for (size_t i = 0; i < count; ++i) {
        int32_t v = (static_cast<int32_t>(samples[i]) * gain_q15) >> Config::AUDIO_GAIN_SHIFT;
        if (v > 32767) v = 32767;
        else if (v < -32768) v = -32768;
        samples[i] = static_cast<int16_t>(v);
    }
}

inline size_t frame_align_bytes(size_t n) {
    const size_t frame_bytes =
        (Config::AUDIO_BITS_PER_SAMPLE / 8) * Config::AUDIO_CHANNELS;
    return n & ~(frame_bytes - 1);
}

void begin_bt(const char* device_name) {
    if (s_ringbuf == nullptr) {
        s_ringbuf = xRingbufferCreate(
            Config::AUDIO_BT_JITTER_BUF_BYTES, RINGBUF_TYPE_BYTEBUF
        );
    }

    Networking::configure_i2s(Config::AUDIO_SAMPLE_RATE);


    a2dp_sink.set_stream_reader(on_a2dp_data, false);
    a2dp_sink.set_sample_rate_callback(on_sample_rate_changed);
    a2dp_sink.set_auto_reconnect(Config::AUDIO_AUTO_RECONNECT);
    a2dp_sink.start(device_name);
}
void on_a2dp_data(const uint8_t* data, uint32_t len) {
    if (s_ringbuf == nullptr || data == nullptr || len == 0) return;

    size_t aligned = frame_align_bytes(static_cast<size_t>(len));
    if (aligned == 0) return;
}

void on_sample_rate_changed(uint16_t rate) {
    if (rate == 0) return;

    s_pending_sample_rate = static_cast<uint32_t>(rate);

}
}