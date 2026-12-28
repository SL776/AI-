// main/main.c —— 双人乒乓对战的启动入口。
// 外设初始化失败不逐个阻塞:声音/电量不可用时游戏照常运行,界面与按键仍可用。
#include "bsp_i2c.h"
#include "bsp_display.h"
#include "bsp_battery.h"
#include "bsp_audio.h"
#include "esp_log.h"
#include "pong_app.h"
#include "pong_sound.h"

static const char *TAG = "pong_main";

void app_main(void)
{
    bsp_i2c_init();
    bsp_i2c_scan();

    if (bsp_display_init() != ESP_OK || !bsp_lvgl_init()) {
        ESP_LOGE(TAG, "display/LVGL init failed, cannot start");
        return;
    }
    bsp_display_backlight(100);

    if (bsp_battery_init() != ESP_OK) {
        ESP_LOGW(TAG, "battery init failed");
    }

    pong_sound_init();
    pong_app_start();

    ESP_LOGI(TAG, "Pong Duel ready");
}
