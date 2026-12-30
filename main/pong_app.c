#include "pong_app.h"

#include "pong_link.h"
#include "pong_model.h"
#include "pong_ui.h"
#include "pong_sound.h"
#include "bsp_button.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include <string.h>

#define TAG "pong_app"
#define TICK_MS        16
#define INPUT_QUEUE_DEPTH 8

typedef enum {
    APP_MENU = 0,
    APP_WAIT,
    APP_PLAY,
    APP_OVER,
} app_state_t;

typedef struct {
    bsp_btn_t btn;
    bsp_btn_ev_t ev;
} input_event_t;

static QueueHandle_t s_input_q;
static TaskHandle_t s_task;
static esp_timer_handle_t s_tick;

static app_state_t s_state;
static pong_role_t s_role;
static pong_model_t s_model;
static uint8_t s_menu_sel;
static uint8_t s_game_id;
static uint8_t s_last_sent_x;
static uint8_t s_heartbeat_ticks;
static bool s_link_up;

void pong_app_enqueue_input(bsp_btn_t btn, bsp_btn_ev_t ev)
{
    input_event_t in = { .btn = btn, .ev = ev };
    if (s_input_q != NULL) (void)xQueueSend(s_input_q, &in, 0);
}

static void back_to_menu(void)
{
    pong_link_stop();
    s_state = APP_MENU;
    s_link_up = false;
    pong_ui_show_menu(s_menu_sel);
}

static void begin_play(void)
{
    pong_model_reset(&s_model, PONG_SIDE_TOP);
    s_state = APP_PLAY;
    s_last_sent_x = s_model.bottom_x;
    s_heartbeat_ticks = 0;
    pong_ui_show_play();
}

// ---------- 链路事件 ----------

static void handle_link_event(const pong_link_event_t *ev)
{
    switch (ev->kind) {
    case PONG_LINK_EV_UP:
        s_link_up = true;
        pong_link_send_hello(s_role);
        break;
    case PONG_LINK_EV_PEER_HELLO:
        pong_link_send_ready(s_game_id);
        break;
    case PONG_LINK_EV_READY:
        s_game_id = ev->game_id;
        begin_play();
        break;
    case PONG_LINK_EV_SNAPSHOT:
        if (s_role == PONG_ROLE_GUEST) {
            pong_model_set_ball(&s_model, ev->snap.ball_x, ev->snap.ball_y);
            pong_model_set_paddle_x(&s_model, PONG_SIDE_TOP, ev->snap.top_x);
            pong_model_set_paddle_x(&s_model, PONG_SIDE_BOTTOM, ev->snap.bottom_x);
            s_model.score_top = ev->snap.score_top;
            s_model.score_bottom = ev->snap.score_bottom;
            s_model.frame = ev->snap.frame;
            if (s_model.score_top >= PONG_WIN_SCORE ||
                s_model.score_bottom >= PONG_WIN_SCORE) {
                s_state = APP_OVER;
                pong_ui_show_over(
                    s_model.score_top >= PONG_WIN_SCORE
                        ? PONG_SIDE_TOP : PONG_SIDE_BOTTOM,
                    s_model.score_top, s_model.score_bottom);
                pong_sound_tone(180, 300);
            }
        }
        break;
    case PONG_LINK_EV_PADDLE:
        if (s_role == PONG_ROLE_HOST) {
            pong_model_set_paddle_x(&s_model, PONG_SIDE_BOTTOM, ev->paddle_x);
        }
        break;
    case PONG_LINK_EV_REMATCH:
        begin_play();
        break;
    case PONG_LINK_EV_LEAVE:
        pong_ui_show_wait("Peer left the match");
        s_state = APP_WAIT;
        break;
    case PONG_LINK_EV_LOST:
        s_link_up = false;
        pong_ui_show_wait("Connection lost");
        s_state = APP_WAIT;
        break;
    default:
        break;
    }
}

// ---------- 按键 ----------

static void apply_local_dir(int8_t dir)
{
    if (s_role == PONG_ROLE_HOST) {
        pong_model_set_dir(&s_model, PONG_SIDE_TOP, dir);
    } else {
        pong_model_set_dir(&s_model, PONG_SIDE_BOTTOM, dir);
    }
}

static void handle_input(const input_event_t *in)
{
    if (s_state == APP_MENU) {
        if (in->ev == BSP_BTN_CLICK) {
            if (in->btn == BSP_BTN_UP) {
                s_menu_sel = 0;
                pong_ui_set_menu_selected(s_menu_sel);
            } else if (in->btn == BSP_BTN_DOWN) {
                s_menu_sel = 1;
                pong_ui_set_menu_selected(s_menu_sel);
            } else if (in->btn == BSP_BTN_OK) {
                s_role = (s_menu_sel == 0) ? PONG_ROLE_HOST : PONG_ROLE_GUEST;
                esp_err_t err = pong_link_start(s_role);
                if (err != ESP_OK) {
                    ESP_LOGE(TAG, "link start failed: %s", esp_err_to_name(err));
                    pong_ui_show_wait("Wi-Fi start failed, restart device");
                    s_state = APP_WAIT;
                    return;
                }
                s_state = APP_WAIT;
                pong_ui_show_wait(s_role == PONG_ROLE_HOST
                    ? "Host hotspot on, waiting..."
                    : "Guest joining host...");
            }
        }
        return;
    }

    // 等待、对战、结算任一状态下,长按确定键都退回菜单。
    if (in->btn == BSP_BTN_OK && in->ev == BSP_BTN_LONG) {
        pong_link_send_leave();
        back_to_menu();
        return;
    }

    if (s_state == APP_OVER) {
        if (in->btn == BSP_BTN_OK && in->ev == BSP_BTN_CLICK) {
            s_game_id++;
            pong_link_send_rematch(s_game_id);
            begin_play();
        } else if (in->btn == BSP_BTN_OK && in->ev == BSP_BTN_LONG) {
            pong_link_send_leave();
            back_to_menu();
        }
        return;
    }

    if (s_state != APP_PLAY) return;

    if (in->btn == BSP_BTN_UP) {
        if (in->ev == BSP_BTN_PRESS) apply_local_dir(-1);
        else if (in->ev == BSP_BTN_RELEASE) apply_local_dir(0);
    } else if (in->btn == BSP_BTN_DOWN) {
        if (in->ev == BSP_BTN_PRESS) apply_local_dir(1);
        else if (in->ev == BSP_BTN_RELEASE) apply_local_dir(0);
    } else if (in->btn == BSP_BTN_OK && in->ev == BSP_BTN_PRESS) {
        if (s_role == PONG_ROLE_HOST) pong_model_serve(&s_model);
    }
}

// ---------- 每拍 ----------

static void tick(void)
{
    pong_link_event_t ev;
    while (pong_link_next_event(&ev)) handle_link_event(&ev);

    input_event_t in;
    while (xQueueReceive(s_input_q, &in, 0) == pdTRUE) handle_input(&in);

    if (s_state != APP_PLAY) return;

    if (s_role == PONG_ROLE_HOST) {
        pong_event_t ev = pong_model_step(&s_model, TICK_MS);
        if (ev == PONG_EV_WALL) pong_sound_tone(620, 40);
        else if (ev == PONG_EV_PADDLE) pong_sound_tone(420, 50);
        else if (ev == PONG_EV_SCORED) pong_sound_tone(220, 120);

        pong_snapshot_t snap = {
            .ball_x = pong_model_ball_x(&s_model),
            .ball_y = pong_model_ball_y(&s_model),
            .top_x = s_model.top_x,
            .bottom_x = s_model.bottom_x,
            .score_top = s_model.score_top,
            .score_bottom = s_model.score_bottom,
            .frame = s_model.frame,
        };
        pong_link_send_snapshot(&snap);

        if (pong_model_is_over(&s_model)) {
            s_state = APP_OVER;
            pong_ui_show_over(s_model.winner, s_model.score_top, s_model.score_bottom);
            pong_sound_tone(180, 300);
        }
    } else {
        // 球拍位置变了立刻上报；没动也定期发一帧心跳，让主机知道链路还活着。
        s_heartbeat_ticks++;
        if (s_model.bottom_x != s_last_sent_x || s_heartbeat_ticks >= 40) {
            s_last_sent_x = s_model.bottom_x;
            s_heartbeat_ticks = 0;
            pong_link_send_paddle(s_model.bottom_x);
        }
    }

    pong_ui_render_play(&s_model);
}

static void app_task(void *arg)
{
    (void)arg;
    while (true) {
        ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(100));
        tick();
    }
}

static void tick_cb(void *arg)
{
    (void)arg;
    if (s_task != NULL) xTaskNotifyGive(s_task);
}

void pong_app_start(void)
{
    s_state = APP_MENU;
    s_menu_sel = 0;
    s_game_id = 0;
    s_link_up = false;
    pong_model_init(&s_model);

    s_input_q = xQueueCreate(INPUT_QUEUE_DEPTH, sizeof(input_event_t));
    if (s_input_q == NULL) {
        ESP_LOGE(TAG, "input queue alloc failed");
        return;
    }
    if (xTaskCreate(app_task, "pong_app", 5120, NULL, 5, &s_task) != pdPASS) {
        ESP_LOGE(TAG, "app task create failed");
        return;
    }

    esp_timer_create_args_t timer_args = {
        .callback = tick_cb,
        .name = "pong_tick",
    };
    ESP_ERROR_CHECK(esp_timer_create(&timer_args, &s_tick));
    ESP_ERROR_CHECK(esp_timer_start_periodic(s_tick, TICK_MS * 1000));

    pong_ui_init();
    pong_ui_show_menu(s_menu_sel);
}
