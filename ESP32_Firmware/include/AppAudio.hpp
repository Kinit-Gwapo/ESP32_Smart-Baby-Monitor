#pragma once

#include <cstring>
#include <functional>
#include <mutex>

#include "sdkconfig.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "edge-impulse-sdk/classifier/ei_run_classifier.h"
#include "esp_afe_config.h"
#include "esp_afe_sr_iface.h"
#include "esp_afe_sr_models.h"
#include "inmp441.hpp"

namespace app
{
    class AppAudio
    {
    private:
        static constexpr int CRYING_IDX = 0;
        static constexpr int NOISE_IDX = 1;

        static constexpr size_t MIC_BLOCK_SIZE = CONFIG_INMP441_BLOCK_SIZE;
        int32_t *m_mic_buffer = nullptr;

        static constexpr int AUDIO_BUFFER_SIZE = 16000;

        float *m_audio_buffer = nullptr;
        float *m_features = nullptr;

        int m_audio_buffer_ptr = 0;
        int m_samples_filled = 0;

        std::mutex m_features_mutex;

        const esp_afe_sr_iface_t *m_afe_handle = nullptr;
        esp_afe_sr_data_t *m_afe_data = nullptr;

        srmodel_list_t *m_models = nullptr;

        std::function<void(bool)> m_crying_fn;
        bool m_crying;

        static void feedTask(void *arg);
        static void detectTask(void *arg);
        static void actionTask(void *arg);

    public:
        bool init(std::function<void(bool)> f)
        {
            m_crying_fn = f;
            m_crying = false;

            m_audio_buffer = new (std::nothrow) float[AUDIO_BUFFER_SIZE]();
            m_features = new (std::nothrow) float[AUDIO_BUFFER_SIZE]();
            m_mic_buffer = new (std::nothrow) int32_t[MIC_BLOCK_SIZE];

            if (m_audio_buffer == nullptr || m_features == nullptr || m_mic_buffer == nullptr) return false;

            m_models = esp_srmodel_init("model");

            if (m_models == nullptr) return false;

            afe_config_t *afe_config = afe_config_init("M", m_models, AFE_TYPE_VC, AFE_MODE_LOW_COST);

            if (afe_config == nullptr) return false;

            m_afe_handle = esp_afe_handle_from_config(afe_config);

            if (m_afe_handle == nullptr)
            {
                afe_config_free(afe_config);
                return false;
            }

            m_afe_data = m_afe_handle->create_from_config(afe_config);

            afe_config_free(afe_config);

            if (m_afe_data == nullptr)
            {
                m_afe_handle = nullptr;
                return false;
            }

            if (inmp441::init() != ESP_OK) return false;

            return true;
        }

        void start()
        {
            xTaskCreatePinnedToCore(feedTask, "feed", 8192, this, 5, nullptr, 0);
            xTaskCreatePinnedToCore(detectTask, "detect", 4096, this, 5, nullptr, 1);
            xTaskCreatePinnedToCore(actionTask, "action", 4096, this, 5, nullptr, 1);
        }
    };

    void AppAudio::feedTask(void *arg)
    {
        AppAudio *obj = static_cast<AppAudio *>(arg);

        const int audio_chunksize = obj->m_afe_handle->get_feed_chunksize(obj->m_afe_data);

        const int feed_channel = obj->m_afe_handle->get_feed_channel_num(obj->m_afe_data);

        if (audio_chunksize <= 0 || feed_channel != 1)
        {
            vTaskDelete(nullptr);
            return;
        }

        int16_t *afe_buffer = new (std::nothrow) int16_t[audio_chunksize];

        if (afe_buffer == nullptr)
        {
            vTaskDelete(nullptr);
            return;
        }

        int buffer_index = 0;

        while (true)
        {
            if (inmp441::read_samples(obj->m_mic_buffer) != ESP_OK) continue;

            for (size_t i = 0; i < MIC_BLOCK_SIZE; ++i)
            {
                afe_buffer[buffer_index++] = static_cast<int16_t>(obj->m_mic_buffer[i] >> 16);

                if (buffer_index == audio_chunksize)
                {
                    obj->m_afe_handle->feed(obj->m_afe_data, afe_buffer);
                    buffer_index = 0;
                }
            }
        }
    }

    void AppAudio::detectTask(void *arg)
    {
        AppAudio *obj = static_cast<AppAudio *>(arg);
        const int afe_chunksize = obj->m_afe_handle->get_fetch_chunksize(obj->m_afe_data);

        while (true)
        {
            afe_fetch_result_t *res = obj->m_afe_handle->fetch(obj->m_afe_data);
            if (res == nullptr || res->ret_value == ESP_FAIL) continue;

            {
                std::lock_guard<std::mutex> guard(obj->m_features_mutex);

                for (int i = 0; i < afe_chunksize; ++i)
                {
                    obj->m_audio_buffer_ptr %= AUDIO_BUFFER_SIZE;
                    obj->m_audio_buffer[obj->m_audio_buffer_ptr++] = static_cast<float>(res->data[i]);

                    if (obj->m_samples_filled < AUDIO_BUFFER_SIZE) obj->m_samples_filled++;
                }

                for (int i = 0; i < AUDIO_BUFFER_SIZE; ++i)
                {
                    obj->m_features[i] = obj->m_audio_buffer[(obj->m_audio_buffer_ptr + i) % AUDIO_BUFFER_SIZE];
                }
            }
        }
    }

    void AppAudio::actionTask(void *arg)
    {
        AppAudio *obj = static_cast<AppAudio *>(arg);
        ei_impulse_result_t result = {nullptr};
        float *features_snapshot = new (std::nothrow) float[AUDIO_BUFFER_SIZE];

        if (features_snapshot == nullptr)
        {
            vTaskDelete(nullptr);
            return;
        }

        auto get_data_fn = [&features_snapshot](size_t offset, size_t length, float *out_ptr) -> int
        {
            memcpy(out_ptr, features_snapshot + offset, length * sizeof(float));
            return 0;
        };

        while (true)
        {
            bool buffer_ready = false;

            {
                std::lock_guard<std::mutex> guard(obj->m_features_mutex);

                if (obj->m_samples_filled >= AUDIO_BUFFER_SIZE)
                {
                    memcpy(features_snapshot, obj->m_features, AUDIO_BUFFER_SIZE * sizeof(float));
                    buffer_ready = true;
                }
            }

            if (buffer_ready)
            {
                signal_t features_signal = {get_data_fn, AUDIO_BUFFER_SIZE};

                if (run_classifier(&features_signal, &result) == EI_IMPULSE_OK)
                {
                    int result_idx = NOISE_IDX;

                    for (uint16_t i = 0; i < EI_CLASSIFIER_LABEL_COUNT; ++i)
                    {
                        if (result.classification[i].value > result.classification[result_idx].value) result_idx = i;
                    }

                    switch (result_idx)
                    {
                    case CRYING_IDX:
                        if (!obj->m_crying)
                        {
                            if (obj->m_crying_fn) obj->m_crying_fn(true);
                            obj->m_crying = true;
                        }
                        break;
                    case NOISE_IDX:
                        if (obj->m_crying)
                        {
                            if (obj->m_crying_fn) obj->m_crying_fn(false);
                            obj->m_crying = false;
                        }
                        break;
                    default:
                        break;
                    }
                }
            }

            vTaskDelay(pdMS_TO_TICKS(1000));
        }
    }
}
