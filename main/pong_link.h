// main/pong_link.h —— 两台 AI Passport 直连的 Wi-Fi / TCP 链路。
//
// 拓扑(方案 B,同一屋内):主机开一个名为 PONG-HOST 的开放热点并监听 TCP,
// 客人作为 STA 连上该热点后直连主机地址。不需要路由器,也不需要公网服务器。
//
// 线程模型与仓库约定一致:链路任务只负责收发字节,把解析后的事件塞进队列;
// 应用(输入/定时器任务)调用 pong_link_next_event() 取走事件,串行改写状态。
#pragma once

#include "pong_proto.h"
#include "esp_err.h"
#include <stdbool.h>
#include <stdint.h>

typedef enum {
    PONG_LINK_EV_NONE = 0,
    PONG_LINK_EV_UP,          // 通道已建立:可以互发 HELLO
    PONG_LINK_EV_PEER_HELLO, // 收到对端 HELLO,peer_role 生效
    PONG_LINK_EV_READY,       // 对端准备好开局
    PONG_LINK_EV_SNAPSHOT,   // 对端快照(主机 -> 客人)
    PONG_LINK_EV_PADDLE,      // 对端球拍位置(客人 -> 主机)
    PONG_LINK_EV_REMATCH,     // 对端请求再来一局
    PONG_LINK_EV_LEAVE,       // 对端主动离开
    PONG_LINK_EV_LOST,        // 连接断开或重连失败
} pong_link_ev_kind_t;

typedef struct {
    uint8_t kind;
    uint8_t peer_role;     // PEER_HELLO 时生效
    uint8_t game_id;       // READY / REMATCH
    uint8_t paddle_x;      // PADDLE
    pong_snapshot_t snap;  // SNAPSHOT
} pong_link_event_t;

// role 取 PONG_ROLE_HOST / PONG_ROLE_GUEST。重复调用返回 ESP_ERR_INVALID_STATE。
esp_err_t pong_link_start(uint8_t role);

// 停链路、关套接字并释放 Wi-Fi。可重复调用。
esp_err_t pong_link_stop(void);

// 取一个应用事件;队列空时返回 false。
bool pong_link_next_event(pong_link_event_t *out);

void pong_link_send_hello(uint8_t role);
void pong_link_send_ready(uint8_t game_id);
void pong_link_send_snapshot(const pong_snapshot_t *s);
void pong_link_send_paddle(uint8_t x);
void pong_link_send_rematch(uint8_t game_id);
void pong_link_send_leave(void);
