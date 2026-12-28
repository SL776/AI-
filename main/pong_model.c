#include "pong_model.h"

#define FX            8                       // 定点倍率
#define BALL_R8       (PONG_BALL_R * FX)
#define W8            (PONG_W * FX)
#define H8            (PONG_H * FX)

static int16_t clamp_i16(int16_t v, int16_t lo, int16_t hi)
{
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

uint8_t pong_model_paddle_max_x(void)
{
    return (uint8_t)(PONG_W - PONG_PADDLE_W);
}

int16_t pong_model_ball_x(const pong_model_t *m)
{
    return m->ball_x8 / FX;
}

int16_t pong_model_ball_y(const pong_model_t *m)
{
    return m->ball_y8 / FX;
}

void pong_model_set_ball(pong_model_t *m, int16_t x, int16_t y)
{
    m->ball_x8 = (int16_t)x * FX;
    m->ball_y8 = (int16_t)y * FX;
}

static void park_ball(pong_model_t *m)
{
    m->serving = 1;
    m->vx = 0;
    m->vy = 0;
    if (m->serve_side == PONG_SIDE_TOP) {
        m->ball_y8 = (PONG_TOP_PAD_Y + PONG_PADDLE_H + PONG_BALL_R + 2) * FX;
    } else {
        m->ball_y8 = (PONG_BOTTOM_PAD_Y - PONG_BALL_R - 2) * FX;
    }
    m->ball_x8 = (PONG_W / 2) * FX;
}

void pong_model_init(pong_model_t *m)
{
    pong_model_reset(m, PONG_SIDE_BOTTOM);
}

void pong_model_reset(pong_model_t *m, uint8_t serve_side)
{
    m->top_x = (uint8_t)((PONG_W - PONG_PADDLE_W) / 2);
    m->bottom_x = (uint8_t)((PONG_W - PONG_PADDLE_W) / 2);
    m->score_top = 0;
    m->score_bottom = 0;
    m->serve_side = (serve_side == PONG_SIDE_TOP) ? PONG_SIDE_TOP : PONG_SIDE_BOTTOM;
    m->over = 0;
    m->winner = PONG_SIDE_TOP;
    m->top_dir = 0;
    m->bottom_dir = 0;
    m->frame = 0;
    park_ball(m);
}

void pong_model_set_dir(pong_model_t *m, uint8_t side, int8_t dir)
{
    if (dir < -1) dir = -1;
    if (dir > 1) dir = 1;
    if (side == PONG_SIDE_TOP) m->top_dir = dir;
    else m->bottom_dir = dir;
}

void pong_model_set_paddle_x(pong_model_t *m, uint8_t side, uint8_t x)
{
    uint8_t max_x = pong_model_paddle_max_x();
    if (x > max_x) x = max_x;
    if (side == PONG_SIDE_TOP) m->top_x = x;
    else m->bottom_x = x;
}

void pong_model_serve(pong_model_t *m)
{
    if (!m->serving || m->over) return;
    m->serving = 0;
    // 发球侧把球打向对方:纵向速度指向对面,横向给一个小角度。
    if (m->serve_side == PONG_SIDE_TOP) {
        m->vy = PONG_BALL_SPEED;
    } else {
        m->vy = -PONG_BALL_SPEED;
    }
    m->vx = (m->frame & 1) ? 30 : -30;
}

static void move_paddles(pong_model_t *m, uint16_t dt_ms)
{
    int32_t step = (int32_t)PONG_PADDLE_SPEED * dt_ms / 1000;
    if (step < 1) step = 1;
    uint8_t max_x = pong_model_paddle_max_x();

    int32_t top = m->top_x + m->top_dir * step;
    m->top_x = (uint8_t)clamp_i16((int16_t)top, 0, max_x);

    int32_t bottom = m->bottom_x + m->bottom_dir * step;
    m->bottom_x = (uint8_t)clamp_i16((int16_t)bottom, 0, max_x);
}

// 球拍反弹:按击中位置偏离中心的程度决定出射角度,并略微加快球速。
static void bounce_off_paddle(pong_model_t *m, uint8_t side)
{
    uint8_t pad_x = (side == PONG_SIDE_TOP) ? m->top_x : m->bottom_x;
    int16_t pad_center = pad_x + PONG_PADDLE_W / 2;
    int16_t ball_px = pong_model_ball_x(m);
    int16_t rel = ball_px - pad_center;                // 负 = 偏左,正 = 偏右
    int16_t half = PONG_PADDLE_W / 2;
    if (rel < -half) rel = -half;
    if (rel > half) rel = half;

    int16_t vx = (int16_t)((rel * PONG_BALL_MAX_VX) / half);
    int16_t speed = (int16_t)(-m->vy);
    if (speed < PONG_BALL_SPEED + 12) speed = PONG_BALL_SPEED + 12;
    if (speed > PONG_BALL_MAX_VY) speed = PONG_BALL_MAX_VY;

    m->vx = vx;
    m->vy = (side == PONG_SIDE_BOTTOM) ? -speed : speed;
    if (side == PONG_SIDE_TOP) {
        m->ball_y8 = (PONG_TOP_PAD_Y + PONG_PADDLE_H + PONG_BALL_R) * FX;
    } else {
        m->ball_y8 = (PONG_BOTTOM_PAD_Y - PONG_BALL_R) * FX;
    }
}

pong_event_t pong_model_step(pong_model_t *m, uint16_t dt_ms)
{
    pong_event_t ev = PONG_EV_NONE;
    if (m->over) return ev;

    move_paddles(m, dt_ms);
    if (m->serving) return ev;

    // 定点积分:位移 = 速度(px/s) * dt,乘以 FX 留在定点系。
    m->ball_x8 += (int16_t)((int32_t)m->vx * dt_ms * FX / 1000);
    m->ball_y8 += (int16_t)((int32_t)m->vy * dt_ms * FX / 1000);

    // 左右边界反弹。
    if (m->ball_x8 < BALL_R8) {
        m->ball_x8 = BALL_R8;
        m->vx = (int16_t)(-m->vx);
        ev = PONG_EV_WALL;
    } else if (m->ball_x8 > W8 - BALL_R8) {
        m->ball_x8 = W8 - BALL_R8;
        m->vx = (int16_t)(-m->vx);
        ev = PONG_EV_WALL;
    }

    int16_t ball_px = pong_model_ball_x(m);
    int16_t ball_py = pong_model_ball_y(m);

    // 下球拍(球向下时)。
    if (m->vy > 0 &&
        ball_py + PONG_BALL_R >= PONG_BOTTOM_PAD_Y &&
        ball_py - PONG_BALL_R <= PONG_BOTTOM_PAD_Y + PONG_PADDLE_H &&
        ball_px >= m->bottom_x - 2 &&
        ball_px <= m->bottom_x + PONG_PADDLE_W + 2) {
        bounce_off_paddle(m, PONG_SIDE_BOTTOM);
        ev = PONG_EV_PADDLE;
    }
    // 上球拍(球向上时)。
    else if (m->vy < 0 &&
             ball_py - PONG_BALL_R <= PONG_TOP_PAD_Y + PONG_PADDLE_H &&
             ball_py + PONG_BALL_R >= PONG_TOP_PAD_Y &&
             ball_px >= m->top_x - 2 &&
             ball_px <= m->top_x + PONG_PADDLE_W + 2) {
        bounce_off_paddle(m, PONG_SIDE_TOP);
        ev = PONG_EV_PADDLE;
    }

    // 得分:球越过边界。
    if (ball_py - PONG_BALL_R > PONG_H) {
        m->score_top++;
        m->serve_side = PONG_SIDE_BOTTOM;   // 漏接的一侧重新发球
        ev = PONG_EV_SCORED;
    } else if (ball_py + PONG_BALL_R < 0) {
        m->score_bottom++;
        m->serve_side = PONG_SIDE_TOP;
        ev = PONG_EV_SCORED;
    } else {
        return ev;
    }

    if (m->score_top >= PONG_WIN_SCORE || m->score_bottom >= PONG_WIN_SCORE) {
        m->over = 1;
        m->winner = (m->score_top >= PONG_WIN_SCORE) ? PONG_SIDE_TOP : PONG_SIDE_BOTTOM;
        ev = PONG_EV_OVER;
    } else {
        park_ball(m);
    }
    return ev;
}

bool pong_model_is_over(const pong_model_t *m)
{
    return m->over != 0;
}
