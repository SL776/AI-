#include "pong_proto.h"

#include <stddef.h>

enum {
    PS_WAIT_MAGIC = 0,
    PS_WAIT_VERSION,
    PS_WAIT_TYPE,
    PS_WAIT_LEN,
    PS_PAYLOAD,
};

static void put_u16le(uint8_t *p, uint16_t v)
{
    p[0] = (uint8_t)(v & 0xffu);
    p[1] = (uint8_t)(v >> 8);
}

static uint16_t get_u16le(const uint8_t *p)
{
    return (uint16_t)p[0] | ((uint16_t)p[1] << 8);
}

uint8_t pong_proto_encode(uint8_t type, const uint8_t *payload, uint8_t len,
                          uint8_t *out)
{
    if (out == NULL || len > PONG_PROTO_PAYLOAD_MAX) return 0;
    if (len > 0 && payload == NULL) return 0;

    out[0] = PONG_PROTO_MAGIC;
    out[1] = PONG_PROTO_VERSION;
    out[2] = type;
    out[3] = len;
    for (uint8_t i = 0; i < len; i++) out[4 + i] = payload[i];
    return (uint8_t)(4u + len);
}

void pong_proto_pack_snapshot(const pong_snapshot_t *s, uint8_t *payload)
{
    int16_t bx = s->ball_x;
    int16_t by = s->ball_y;
    put_u16le(payload + 0, (uint16_t)bx);
    put_u16le(payload + 2, (uint16_t)by);
    payload[4] = s->top_x;
    payload[5] = s->bottom_x;
    payload[6] = s->score_top;
    payload[7] = s->score_bottom;
    put_u16le(payload + 8, s->frame);
}

void pong_proto_unpack_snapshot(const uint8_t *payload, pong_snapshot_t *s)
{
    s->ball_x = (int16_t)get_u16le(payload + 0);
    s->ball_y = (int16_t)get_u16le(payload + 2);
    s->top_x = payload[4];
    s->bottom_x = payload[5];
    s->score_top = payload[6];
    s->score_bottom = payload[7];
    s->frame = get_u16le(payload + 8);
}

void pong_parser_init(pong_parser_t *p)
{
    p->state = PS_WAIT_MAGIC;
    p->len = 0;
    p->type = 0;
    p->payload_len = 0;
}

bool pong_parser_feed(pong_parser_t *p, uint8_t byte, uint8_t *type,
                      uint8_t *payload, uint8_t *payload_len)
{
    switch (p->state) {
    case PS_WAIT_MAGIC:
        if (byte == PONG_PROTO_MAGIC) p->state = PS_WAIT_VERSION;
        return false;
    case PS_WAIT_VERSION:
        if (byte == PONG_PROTO_VERSION) {
            p->state = PS_WAIT_TYPE;
        } else {
            p->state = PS_WAIT_MAGIC;   // 版本不符,重新对齐
        }
        return false;
    case PS_WAIT_TYPE:
        p->type = byte;
        p->state = PS_WAIT_LEN;
        return false;
    case PS_WAIT_LEN:
        if (byte > PONG_PROTO_PAYLOAD_MAX) {
            p->state = PS_WAIT_MAGIC;   // 非法长度,放弃这一帧
            return false;
        }
        p->payload_len = byte;
        p->len = 0;
        if (byte == 0) {
            p->state = PS_WAIT_MAGIC;
            *type = p->type;
            *payload_len = 0;
            return true;
        }
        p->state = PS_PAYLOAD;
        return false;
    case PS_PAYLOAD:
        p->buf[p->len++] = byte;
        if (p->len < p->payload_len) return false;
        p->state = PS_WAIT_MAGIC;
        *type = p->type;
        *payload_len = p->payload_len;
        for (uint8_t i = 0; i < p->payload_len; i++) payload[i] = p->buf[i];
        return true;
    default:
        p->state = PS_WAIT_MAGIC;
        return false;
    }
}
