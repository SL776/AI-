// main/pong_app.h —— 游戏控制器:串起菜单、链路、模型、界面与音效。
#pragma once

#include "bsp_button.h"

void pong_app_start(void);

// 由 main.c 的按键回调调用,把按键事件放进应用队列。
void pong_app_enqueue_input(bsp_btn_t btn, bsp_btn_ev_t ev);
