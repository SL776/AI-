#include "pong_ui.h"

#include "bsp_display.h"
#include "bsp_battery.h"
#include "lvgl.h"
#include <stdio.h>
#include <string.h>

#define UI_BG      0x12161f
#define UI_PANEL   0x1e2532
#define UI_INK     0xf2f5f7
#define UI_MUTED   0x8a94a3
#define UI_HOST    0xffb020
#define UI_GUEST   0x4fd1c5
#define UI_BALL    0xffffff

static lv_obj_t *s_bat;

static lv_obj_t *s_menu_scr;
static lv_obj_t *s_menu_host;
static lv_obj_t *s_menu_guest;

static lv_obj_t *s_wait_scr;
static lv_obj_t *s_wait_line;

static lv_obj_t *s_play_scr;
static lv_obj_t *s_score;
static lv_obj_t *s_top_pad;
static lv_obj_t *s_bottom_pad;
static lv_obj_t *s_ball;

static lv_obj_t *s_over_scr;
static lv_obj_t *s_over_title;
static lv_obj_t *s_over_score;

static void refresh_battery(void)
{
    if (s_bat == NULL) return;
    int soc = bsp_battery_soc();
    char buf[16];
    snprintf(buf, sizeof(buf), "%d%%", soc);
    lv_label_set_text(s_bat, buf);
}

static lv_obj_t *make_bg(lv_obj_t *scr)
{
    lv_obj_set_style_bg_color(scr, lv_color_hex(UI_BG), 0);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);
    return scr;
}

static lv_obj_t *make_panel(lv_obj_t *parent, int x, int y, int w, int h,
                            uint32_t color)
{
    lv_obj_t *p = lv_obj_create(parent);
    lv_obj_remove_style_all(p);
    lv_obj_set_size(p, w, h);
    lv_obj_set_pos(p, x, y);
    lv_obj_set_style_bg_color(p, lv_color_hex(color), 0);
    lv_obj_set_style_radius(p, 8, 0);
    return p;
}

static lv_obj_t *make_label(lv_obj_t *parent, int x, int y, int w, int h,
                            uint32_t color, lv_text_align_t align)
{
    lv_obj_t *l = lv_label_create(parent);
    lv_obj_set_pos(l, x, y);
    lv_obj_set_size(l, w, h);
    lv_obj_set_style_text_color(l, lv_color_hex(color), 0);
    lv_obj_set_style_text_align(l, align, 0);
    lv_obj_set_style_text_font(l, &lv_font_montserrat_14, 0);
    return l;
}

static void add_battery(lv_obj_t *scr)
{
    s_bat = make_label(scr, 190, 6, 44, 18, UI_MUTED, LV_TEXT_ALIGN_RIGHT);
    refresh_battery();
}

void pong_ui_init(void)
{
    s_bat = NULL;
    s_menu_scr = s_menu_host = s_menu_guest = NULL;
    s_wait_scr = s_wait_line = NULL;
    s_play_scr = s_score = s_top_pad = s_bottom_pad = s_ball = NULL;
    s_over_scr = s_over_title = s_over_score = NULL;
}

void pong_ui_show_menu(uint8_t selected)
{
    if (!bsp_lvgl_lock(500)) return;

    s_menu_scr = lv_obj_create(NULL);
    make_bg(s_menu_scr);
    add_battery(s_menu_scr);

    lv_obj_t *title = make_label(s_menu_scr, 0, 34, 240, 30, UI_INK,
                                 LV_TEXT_ALIGN_CENTER);
    lv_label_set_text(title, "PONG DUEL");
    lv_obj_set_style_text_font(title, &lv_font_montserrat_20, 0);

    s_menu_host = make_panel(s_menu_scr, 24, 110, 192, 56, UI_PANEL);
    lv_obj_t *h = make_label(s_menu_host, 0, 14, 192, 28, UI_HOST,
                             LV_TEXT_ALIGN_CENTER);
    lv_label_set_text(h, "1  Host: open hotspot");

    s_menu_guest = make_panel(s_menu_scr, 24, 186, 192, 56, UI_PANEL);
    lv_obj_t *g = make_label(s_menu_guest, 0, 14, 192, 28, UI_GUEST,
                             LV_TEXT_ALIGN_CENTER);
    lv_label_set_text(g, "2  Guest: join host");

    lv_obj_t *hint = make_label(s_menu_scr, 0, 272, 240, 20, UI_MUTED,
                                LV_TEXT_ALIGN_CENTER);
    lv_label_set_text(hint, "Up/Down select, OK confirm");

    pong_ui_set_menu_selected(selected);
    lv_screen_load(s_menu_scr);
    bsp_lvgl_unlock();
}

void pong_ui_set_menu_selected(uint8_t selected)
{
    if (s_menu_host == NULL || s_menu_guest == NULL) return;
    lv_obj_set_style_bg_color(s_menu_host,
        lv_color_hex(selected == 0 ? UI_HOST : UI_PANEL), 0);
    lv_obj_set_style_bg_color(s_menu_guest,
        lv_color_hex(selected == 1 ? UI_GUEST : UI_PANEL), 0);
}

void pong_ui_show_wait(const char *line)
{
    if (!bsp_lvgl_lock(500)) return;

    s_wait_scr = lv_obj_create(NULL);
    make_bg(s_wait_scr);
    add_battery(s_wait_scr);

    s_wait_line = make_label(s_wait_scr, 16, 130, 208, 60, UI_INK,
                             LV_TEXT_ALIGN_CENTER);
    lv_label_set_text(s_wait_line, line ? line : "Waiting...");

    lv_obj_t *sub = make_label(s_wait_scr, 16, 210, 208, 24, UI_MUTED,
                               LV_TEXT_ALIGN_CENTER);
    lv_label_set_text(sub, "Keep two devices close together");

    lv_screen_load(s_wait_scr);
    bsp_lvgl_unlock();
}

void pong_ui_set_wait_line(const char *line)
{
    if (!bsp_lvgl_lock(200)) return;
    if (s_wait_line != NULL && line != NULL) {
        lv_label_set_text(s_wait_line, line);
    }
    bsp_lvgl_unlock();
}

void pong_ui_show_play(void)
{
    if (!bsp_lvgl_lock(500)) return;

    s_play_scr = lv_obj_create(NULL);
    make_bg(s_play_scr);
    add_battery(s_play_scr);

    s_score = make_label(s_play_scr, 0, 6, 240, 22, UI_INK, LV_TEXT_ALIGN_CENTER);
    lv_label_set_text(s_score, "0 : 0");

    s_top_pad = make_panel(s_play_scr,
        (PONG_W - PONG_PADDLE_W) / 2, PONG_TOP_PAD_Y,
        PONG_PADDLE_W, PONG_PADDLE_H, UI_HOST);
    s_bottom_pad = make_panel(s_play_scr,
        (PONG_W - PONG_PADDLE_W) / 2, PONG_BOTTOM_PAD_Y,
        PONG_PADDLE_W, PONG_PADDLE_H, UI_GUEST);

    s_ball = lv_obj_create(s_play_scr);
    lv_obj_remove_style_all(s_ball);
    lv_obj_set_size(s_ball, PONG_BALL_R * 2, PONG_BALL_R * 2);
    lv_obj_set_style_bg_color(s_ball, lv_color_hex(UI_BALL), 0);
    lv_obj_set_style_radius(s_ball, LV_RADIUS_CIRCLE, 0);

    lv_screen_load(s_play_scr);
    bsp_lvgl_unlock();
}

void pong_ui_render_play(const pong_model_t *m)
{
    if (!bsp_lvgl_lock(200)) return;

    if (s_score != NULL) {
        char buf[16];
        snprintf(buf, sizeof(buf), "%d : %d", m->score_top, m->score_bottom);
        lv_label_set_text(s_score, buf);
    }
    if (s_top_pad != NULL) {
        lv_obj_set_pos(s_top_pad, m->top_x, PONG_TOP_PAD_Y);
    }
    if (s_bottom_pad != NULL) {
        lv_obj_set_pos(s_bottom_pad, m->bottom_x, PONG_BOTTOM_PAD_Y);
    }
    if (s_ball != NULL) {
        lv_obj_set_pos(s_ball,
            pong_model_ball_x(m) - PONG_BALL_R,
            pong_model_ball_y(m) - PONG_BALL_R);
    }
    refresh_battery();
    bsp_lvgl_unlock();
}

void pong_ui_show_over(uint8_t winner, uint8_t score_top, uint8_t score_bottom)
{
    if (!bsp_lvgl_lock(500)) return;

    s_over_scr = lv_obj_create(NULL);
    make_bg(s_over_scr);
    add_battery(s_over_scr);

    s_over_title = make_label(s_over_scr, 0, 96, 240, 34, UI_INK,
                              LV_TEXT_ALIGN_CENTER);
    lv_label_set_text(s_over_title,
        winner == PONG_SIDE_TOP ? "Host wins" : "Guest wins");
    lv_obj_set_style_text_font(s_over_title, &lv_font_montserrat_20, 0);

    s_over_score = make_label(s_over_scr, 0, 150, 240, 24, UI_MUTED,
                               LV_TEXT_ALIGN_CENTER);
    char buf[16];
    snprintf(buf, sizeof(buf), "%d : %d", score_top, score_bottom);
    lv_label_set_text(s_over_score, buf);

    lv_obj_t *hint = make_label(s_over_scr, 0, 230, 240, 20, UI_MUTED,
                                LV_TEXT_ALIGN_CENTER);
    lv_label_set_text(hint, "OK rematch, long OK exit");

    lv_screen_load(s_over_scr);
    bsp_lvgl_unlock();
}
