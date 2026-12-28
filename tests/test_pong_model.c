// Host-only tests for the pure game model. No ESP-IDF / LVGL needed.
#include <assert.h>
#include <stdio.h>
#include "../main/pong_model.h"

#define TICK_PROXY 16

static void test_init_state(void)
{
    pong_model_t m;
    pong_model_init(&m);
    assert(m.score_top == 0 && m.score_bottom == 0);
    assert(m.serving == 1);
    assert(pong_model_ball_x(&m) == PONG_W / 2);
    assert(pong_model_is_over(&m) == false);
    printf("ok init state\n");
}

static void test_serve_moves_ball(void)
{
    pong_model_t m;
    pong_model_init(&m);
    pong_model_serve(&m);
    assert(m.serving == 0);
    int16_t x0 = pong_model_ball_x(&m);
    pong_model_step(&m, TICK_PROXY);
    (void)x0;
    assert(m.vy != 0);
    printf("ok serve moves ball\n");
}

static void test_paddle_clamp(void)
{
    pong_model_t m;
    pong_model_init(&m);
    pong_model_set_paddle_x(&m, PONG_SIDE_TOP, 255);
    assert(m.top_x == pong_model_paddle_max_x());
    pong_model_set_paddle_x(&m, PONG_SIDE_BOTTOM, 0);
    assert(m.bottom_x == 0);
    printf("ok paddle clamp\n");
}

static void test_scores_and_win(void)
{
    pong_model_t m;
    pong_model_init(&m);

    // 把球放到下半场并向下冲,下拍漏接 => 上侧得分。
    pong_model_set_ball(&m, PONG_W / 2, PONG_H - 10);
    m.vy = 200;
    m.vx = 0;
    m.serving = 0;
    for (int i = 0; i < 40 && !pong_model_is_over(&m); i++) {
        pong_model_step(&m, TICK_PROXY);
    }
    assert(m.score_top == 1);

    // 打到 6:6,再得一分应当分出胜负。
    m.score_top = 6;
    m.score_bottom = 6;
    pong_model_set_ball(&m, PONG_W / 2, PONG_H - 10);
    m.vy = 200;
    m.serving = 0;
    for (int i = 0; i < 40 && !pong_model_is_over(&m); i++) {
        pong_model_step(&m, TICK_PROXY);
    }
    assert(pong_model_is_over(&m));
    assert(m.winner == PONG_SIDE_TOP);
    printf("ok scores and win\n");
}

static void test_wall_bounce(void)
{
    pong_model_t m;
    pong_model_init(&m);
    pong_model_serve(&m);
    pong_model_set_ball(&m, PONG_BALL_R, PONG_H / 2);
    m.vx = -80;
    m.vy = 60;
    pong_model_step(&m, TICK_PROXY);
    assert(m.vx > 0);
    printf("ok wall bounce\n");
}


int main(void)
{
    test_init_state();
    test_paddle_clamp();
    test_serve_moves_ball();
    test_wall_bounce();
    test_scores_and_win();
    printf("all model tests passed\n");
    return 0;
}
