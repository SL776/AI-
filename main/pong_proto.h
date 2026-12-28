// main/pong_proto.h —— 联机报文编解码(纯 C,可宿主测试)。
//
// 链路是 TCP 可靠流,本身保证有序和重传,所以应用层不再做停等确认;只做
// 定长帧拆分和版本校验。帧格式(小端无关):
//   [0] 0x50 魔数   [1] 协议版本   [2] 类型   [3] 负载长度   [4..] 负载
#pragma once

#include <stdbool.h>
#include <stdint.h>

#define PONG_PROTO_MAGIC       0x50u
#define PONG_PROTO_VERSION      1u
#define PONG_PROTO_PAYLOAD_MAX  10u
#define PONG_PROTO_FRAME_MAX   (4u + PONG_PROTO_PAYLOAD_MAX)

typedef enum {
    PONG_MSG_HELLO = 1,    // 负载 [role]
    PONG_MSG_READY = 2,    // 负载 [game_id]
    PONG_MSG_SNAPSHOT = 3, // 负载 10 字节,见 pong_snapshot_t
    PONG_MSG_PADDLE = 4,   // 负载 [bottom_x]
    PONG_MSG_REMATCH = 5,  // 负载 [game_id]
    PONG_MSG_LEAVE = 6,    // 无负载
} pong_msg_type_t;

// 快照载荷的字段(主机 -> 客人)。坐标为像素,比分 0..PONG_WIN_SCORE。
typedef struct {
    int16_t ball_x;
    int16_t ball_y;
    uint8_t top_x;
    uint8_t bottom_x;
    uint8_t score_top;
    uint8_t score_bottom;
    uint16_t frame;
} pong_snapshot_t;

// 编码一帧。out 至少 PONG_PROTO_FRAME_MAX 字节;返回帧长,0 表示参数非法。
uint8_t pong_proto_encode(uint8_t type, const uint8_t *payload, uint8_t len,
                          uint8_t *out);

// 快照打包/解包,负载正好 10 字节。
void pong_proto_pack_snapshot(const pong_snapshot_t *s, uint8_t *payload);
void pong_proto_unpack_snapshot(const uint8_t *payload, pong_snapshot_t *s);

// 逐字节喂入的帧解析器。吐出完整一帧时返回 true。
typedef struct {
    uint8_t buf[PONG_PROTO_FRAME_MAX];
    uint8_t len;
    uint8_t state;   // 内部状态机,不对外解释
    uint8_t type;
    uint8_t payload_len;
} pong_parser_t;

void pong_parser_init(pong_parser_t *p);
bool pong_parser_feed(pong_parser_t *p, uint8_t byte, uint8_t *type,
                      uint8_t *payload, uint8_t *payload_len);
