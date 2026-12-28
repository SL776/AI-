// main/pong_ui.h —— 本游戏自己的四屏界面(菜单 / 等待 / 对战 / 结算)。
// 不沿用基线测试菜单外壳;所有 lv_* 调用都在持 LVGL 锁的前提下进行。
#pragma once

#include "pong_model.h"

void pong_ui_init(void);

// selected: 0 = 主机,1 = 客人。
void pong_ui_show_menu(uint8_t selected);
void pong_ui_set_menu_selected(uint8_t selected);

void pong_ui_show_wait(const char *line);
void pong_ui_set_wait_line(const char *line);

void pong_ui_show_play(void);
void pong_ui_render_play(const pong_model_t *m);

void pong_ui_show_over(uint8_t winner, uint8_t score_top, uint8_t score_bottom);
