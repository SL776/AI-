// main/pong_sound.h —— 短提示音队列。音频芯片不可用时所有调用为空操作。
#pragma once

#include <stdint.h>

void pong_sound_init(void);
void pong_sound_tone(uint16_t hz, uint16_t ms);
void pong_sound_deinit(void);
