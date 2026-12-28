#include "pong_sound.h"

#include "bsp_audio.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include <string.h>
#include <stdlib.h>

#define TAG "pong_sound"
#define SAMPLE_RATE 16000
#define CHUNK_SAMPLES 256
#define TONE_QUEUE_DEPTH 4

typedef struct {
    uint16_t hz;
    uint16_t ms;
} tone_cmd_t;

static QueueHandle_t s_q;
static TaskHandle_t s_task;
static volatile bool s_ok;
static volatile bool s_running;

static void play_one(uint16_t hz, uint16_t ms)
{
    if (!s_ok || hz == 0) return;
    int16_t buf[CHUNK_SAMPLES];
    uint32_t total = (uint32_t)SAMPLE_RATE * ms / 1000;
    uint32_t phase = 0;
    uint32_t half = (hz > 0) ? (SAMPLE_RATE / (2u * hz)) : 1;

    for (uint32_t i = 0; i < total; i += CHUNK_SAMPLES) {
        uint32_t n = CHUNK_SAMPLES;
        if (i + n > total) n = total - i;
        for (uint32_t k = 0; k < n; k++) {
            phase++;
            buf[k] = (phase < half) ? 9000 : -9000;
            if (phase >= half * 2) phase = 0;
        }
        if (bsp_audio_write(buf, (size_t)n * sizeof(int16_t)) != ESP_OK) {
            s_ok = false;
            return;
        }
    }
}

static void sound_task(void *arg)
{
    (void)arg;
    tone_cmd_t cmd;
    while (s_running) {
        if (xQueueReceive(s_q, &cmd, portMAX_DELAY) == pdTRUE) {
            play_one(cmd.hz, cmd.ms);
        }
    }
    vTaskDelete(NULL);
}

void pong_sound_init(void)
{
    s_ok = false;
    if (bsp_audio_init() != ESP_OK) {
        ESP_LOGW(TAG, "audio init failed, sound muted");
        return;
    }
    if (bsp_audio_set_format(SAMPLE_RATE, 16, 1) != ESP_OK) {
        ESP_LOGW(TAG, "audio format failed, sound muted");
        return;
    }
    bsp_audio_set_volume(70);
    s_ok = true;

    s_q = xQueueCreate(TONE_QUEUE_DEPTH, sizeof(tone_cmd_t));
    if (s_q == NULL) return;
    s_running = true;
    xTaskCreate(sound_task, "pong_sound", 3072, NULL, 4, &s_task);
}

void pong_sound_tone(uint16_t hz, uint16_t ms)
{
    if (!s_ok || s_q == NULL) return;
    tone_cmd_t cmd = { .hz = hz, .ms = ms };
    (void)xQueueSend(s_q, &cmd, 0);
}

void pong_sound_deinit(void)
{
    s_running = false;
    if (s_task != NULL) {
        vTaskDelete(s_task);
        s_task = NULL;
    }
    if (s_q != NULL) {
        vQueueDelete(s_q);
        s_q = NULL;
    }
    s_ok = false;
}
