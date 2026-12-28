// Host-only tests for the protocol framing. No ESP-IDF needed.
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../main/pong_proto.h"
#include "../main/pong_model.h"

static void test_hello_roundtrip(void)
{
    uint8_t frame[PONG_PROTO_FRAME_MAX];
    uint8_t role = PONG_ROLE_GUEST;
    uint8_t flen = pong_proto_encode(PONG_MSG_HELLO, &role, 1, frame);
    assert(flen == 5);

    pong_parser_t p;
    pong_parser_init(&p);
    uint8_t type, payload[PONG_PROTO_PAYLOAD_MAX], plen = 0;
    bool got = false;
    for (uint8_t i = 0; i < flen; i++) {
        got = pong_parser_feed(&p, frame[i], &type, payload, &plen);
    }
    assert(got);
    assert(type == PONG_MSG_HELLO && plen == 1 && payload[0] == role);
    printf("ok hello roundtrip\n");
}

static void test_snapshot_roundtrip(void)
{
    pong_snapshot_t in = {
        .ball_x = -120, .ball_y = 300, .top_x = 10, .bottom_x = 200,
        .score_top = 3, .score_bottom = 5, .frame = 1024,
    };
    uint8_t payload[10];
    pong_proto_pack_snapshot(&in, payload);

    pong_snapshot_t out;
    pong_proto_unpack_snapshot(payload, &out);
    assert(out.ball_x == in.ball_x && out.ball_y == in.ball_y);
    assert(out.top_x == in.top_x && out.bottom_x == in.bottom_x);
    assert(out.score_top == in.score_top && out.score_bottom == in.score_bottom);
    assert(out.frame == in.frame);
    printf("ok snapshot roundtrip\n");
}

static void test_split_stream_and_garbage(void)
{
    uint8_t frame[PONG_PROTO_FRAME_MAX];
    uint8_t role = PONG_ROLE_HOST;
    uint8_t flen = pong_proto_encode(PONG_MSG_READY, &role, 1, frame);

    pong_parser_t p;
    pong_parser_init(&p);
    uint8_t type, payload[PONG_PROTO_PAYLOAD_MAX], plen = 0;
    bool got = false;

    // 先喂一段垃圾和错误版本号,解析器应自行重新对齐。
    for (int i = 0; i < 8; i++) {
        pong_parser_feed(&p, 0x00, &type, payload, &plen);
    }
    pong_parser_feed(&p, PONG_PROTO_MAGIC, &type, payload, &plen);
    pong_parser_feed(&p, 0x09, &type, payload, &plen); // 错误版本

    for (uint8_t i = 0; i < flen; i++) {
        got = pong_parser_feed(&p, frame[i], &type, payload, &plen);
    }
    assert(got);
    assert(type == PONG_MSG_READY && plen == 1 && payload[0] == role);
    printf("ok split stream resync\n");
}

static void test_oversize_length_dropped(void)
{
    pong_parser_t p;
    pong_parser_init(&p);
    uint8_t type, payload[PONG_PROTO_PAYLOAD_MAX], plen = 0;
    bool got = false;
    uint8_t bad[4] = { PONG_PROTO_MAGIC, PONG_PROTO_VERSION, PONG_MSG_PADDLE, 12 };
    for (uint8_t i = 0; i < 4; i++) {
        got = pong_parser_feed(&p, bad[i], &type, payload, &plen);
    }
    assert(!got);
    printf("ok oversize dropped\n");
}

int main(void)
{
    test_hello_roundtrip();
    test_snapshot_roundtrip();
    test_split_stream_and_garbage();
    test_oversize_length_dropped();
    printf("all proto tests passed\n");
    return 0;
}
