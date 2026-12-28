#!/bin/sh
# 纯逻辑层宿主测试:不依赖 ESP-IDF,在普通电脑上用系统 C 编译器跑。
set -e
cd "$(dirname "$0")/.."

CC="${CC:-cc}"
CFLAGS="-std=c11 -Wall -Wextra -Werror -Imain"

echo "== model =="
$CC $CFLAGS tests/test_pong_model.c main/pong_model.c -o /tmp/pong_test_model
/tmp/pong_test_model

echo "== proto =="
$CC $CFLAGS tests/test_pong_proto.c main/pong_proto.c -o /tmp/pong_test_proto
/tmp/pong_test_proto

echo "all host tests passed"
