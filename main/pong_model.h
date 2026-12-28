// main/pong_model.h —— 双人乒乓的纯规则模型。
//
// 只依赖标准 C,不碰 ESP-IDF / LVGL / 网络,因此 tests/ 下的宿主测试可以直接
// 编译它。联机同步时,主机(HOST)运行本模型并把状态快照发给客人(GUEST);
// 客人把快照写回自己的模型,只把自己的球拍位置上报给主机。
//
// 小球位置用 1/8 像素定点数存储(ball_x8 / ball_y8),避免 16ms 帧长下
// 整数位移不足 1 像素而丢帧;对外通过取值函数换算成像素。
#pragma once

#include <stdbool.h>
#include <stdint.h>

// 面板 240 x 320 竖屏,球桌上半部是主机球拍、下半部是客人球拍(见 pong_link)。
#define PONG_W              240
#define PONG_H              320
#define PONG_PADDLE_W       44
#define PONG_PADDLE_H       8
#define PONG_TOP_PAD_Y      26
#define PONG_BOTTOM_PAD_Y   (PONG_H - 26 - PONG_PADDLE_H)
#define PONG_BALL_R         4
#define PONG_WIN_SCORE      7

#define PONG_PADDLE_SPEED   150   // px/s
#define PONG_BALL_SPEED     96    // 初始纵向速度 px/s
#define PONG_BALL_MAX_VY    176
#define PONG_BALL_MAX_VX    120

typedef enum {
    PONG_ROLE_HOST = 0,
    PONG_ROLE_GUEST = 1,
} pong_role_t;

typedef enum {
    PONG_SIDE_TOP = 0,
    PONG_SIDE_BOTTOM = 1,
} pong_side_t;

typedef enum {
    PONG_EV_NONE = 0,
    PONG_EV_WALL,      // 球撞到左右边界
    PONG_EV_PADDLE,    // 球撞到球拍
    PONG_EV_SCORED,    // 一方得分
    PONG_EV_OVER,      // 达到胜分,本局结束
} pong_event_t;

typedef struct {
    uint8_t top_x;        // 上球拍左边界(像素)
    uint8_t bottom_x;     // 下球拍左边界(像素)
    int16_t ball_x8;      // 球心,1/8 像素
    int16_t ball_y8;
    int16_t vx;           // px/s
    int16_t vy;
    uint8_t score_top;
    uint8_t score_bottom;
    uint8_t serve_side;   // 下一球由哪一侧发球(球停在该侧)
    uint8_t serving;      // 1 = 球尚未发出,停在发球侧
    uint8_t over;
    uint8_t winner;       // over 时生效:PONG_SIDE_TOP / PONG_SIDE_BOTTOM
    int8_t top_dir;       // 球拍按住方向:-1 左,0 停,+1 右
    int8_t bottom_dir;
    uint16_t frame;       // 帧计数,随快照上报用于发现失步
} pong_model_t;

// 初始化到开局状态,默认下侧发球。
void pong_model_init(pong_model_t *m);

// 清空比分并重新开局,serve_side 指定第一球由谁发。
void pong_model_reset(pong_model_t *m, uint8_t serve_side);

// 按住/松开球拍。dir 取 -1 / 0 / +1。
void pong_model_set_dir(pong_model_t *m, uint8_t side, int8_t dir);

// 直接设置球拍位置(联机对端状态写回用),自动夹紧边界。
void pong_model_set_paddle_x(pong_model_t *m, uint8_t side, uint8_t x);

// 发出当前停住的球(发球侧指向对方)。
void pong_model_serve(pong_model_t *m);

// 推进一帧。dt_ms 为本帧时长(毫秒),返回本帧发生的事件。
pong_event_t pong_model_step(pong_model_t *m, uint16_t dt_ms);

bool pong_model_is_over(const pong_model_t *m);

// 球拍左边界的合法上限。
uint8_t pong_model_paddle_max_x(void);

// 小球球心坐标(像素,取整)。
int16_t pong_model_ball_x(const pong_model_t *m);
int16_t pong_model_ball_y(const pong_model_t *m);

// 由像素坐标写回小球位置(联机快照写回用)。
void pong_model_set_ball(pong_model_t *m, int16_t x, int16_t y);
