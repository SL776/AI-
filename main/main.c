// main/main.c —— 双人乒乓对战的启动入口。
// 外设初始化失败不逐个阻塞:声音/电量不可用时游戏照常运行,界面与按键仍可用。
#include "bsp_i2c.h"
#include "bsp_display.h"
#include "bsp_battery.h"
#include "bsp_button.h"
#include "bsp_pins.h"
#include "key_guard.h"
#include "esp_log.h"
#include "esp_sleep.h"
#include "esp_timer.h"
#include "pong_app.h"
#include "pong_sound.h"

static const char *TAG = "pong_main";

// 唤醒键按住启动时,挡住按键动作直到松手;10 秒是兜底 deadline。
#define KEY_GUARD_MAX_US (10LL * 1000 * 1000)

static key_guard_t s_key_guard;
static volatile bool s_input_ready;

// 按键回调跑在共享 esp_timer 任务里,只入队,不碰 LVGL。
static void on_key(bsp_btn_t btn, bsp_btn_ev_t ev, void *user)
{
    (void)user;
    // 先吃守卫:唤醒后那颗键还按着,松手前的事件一律吞掉。
    if (key_guard_consume(&s_key_guard, ev == BSP_BTN_RELEASE,
                          esp_timer_get_time())) {
        return;
    }
    if (!s_input_ready) return;
    pong_app_enqueue_input(btn, ev);
}

void app_main(void)
{
    const uint32_t wake_causes = esp_sleep_get_wakeup_causes();
    if (wake_causes & (1u << ESP_SLEEP_WAKEUP_GPIO)) {
        key_guard_arm(&s_key_guard, esp_timer_get_time(), KEY_GUARD_MAX_US);
        ESP_LOGI(TAG, "按键唤醒:先屏蔽按键动作,直到松手");
    }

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

    ESP_ERROR_CHECK(bsp_button_init(on_key, NULL));
    if (s_key_guard.armed) {
        const bool released = bsp_button_read_mv() >= BSP_BTN_MV_RELEASED_MIN;
        key_guard_sync_released(&s_key_guard, released);
    }
    s_input_ready = true;

    ESP_LOGI(TAG, "Pong Duel ready");
}
