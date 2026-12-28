# Pong Duel — 双人 Wi-Fi 实时乒乓对战

一台 FoloToy AI Passport 当主机开热点,另一台客人直连,两台机器本地对战,
不经过路由器,也不经过公网服务器。先得 7 分者胜。

## 玩法

- 主机(Host):屏幕上方球拍,橙色;负责跑球的物理规则,把画面状态发给客人。
- 客人(Guest):屏幕下方球拍,青色;只把自己球拍的位置报给主机。
- 按键:上 / 下按住移动球拍;确定键发球;结算页确定键再来一局,长按确定键退回菜单。
- 两台设备放在同一屋内,距离越近越好。

## 目录结构

```
main/
  pong_model.c/.h   纯规则:球拍、球、比分、胜负(不依赖任何硬件,可在电脑上测)
  pong_proto.c/.h    联机报文打包拆包(纯 C,可在电脑上测)
  pong_link.c/.h     Wi-Fi 热点 / 直连 + TCP 收发
  pong_ui.c/.h       菜单 / 等待 / 对战 / 结算四个画面
  pong_sound.c/.h    短提示音,音频不可用时自动静音
  pong_app.c/.h      控制器:串起按键、链路、模型、画面、声音
  main.c             启动入口
tests/               电脑上可直接跑的逻辑测试
tools/host_tests.sh  逻辑测试脚本
```

## 在电脑上跑逻辑测试(不需要开发板)

```
sh tools/host_tests.sh
```

## 编译固件(需要 ESP-IDF 5.5.3)

```
. $IDF_PATH/export.sh
idf.py set-target esp32c3
idf.py build
```

发布前用 `./tools/validate.sh --firmware` 生成从 0x0 烧录的合并固件。

## 联机参数(写死在代码里)

- 热点名 PONG-HOST,开放认证,通道 6
- TCP 端口 3333,客人连接地址 192.168.4.1
- 帧格式:魔数 0x50,版本 1,类型 + 长度 + 负载

## 交付状态

- 已完成:游戏规则、报文协议、Wi-Fi/TCP 链路、四个画面、提示音、主机逻辑测试、协议测试;GitHub Actions 云端静态检查和固件编译均已通过。
- 未在真机验证:两台设备配对联机、声音、电量显示、断连提示。这些需要两台 AI Passport 实体设备,见仓库 docs 指南。

## English summary

A two-device local Pong duel for FoloToy AI Passport over Wi-Fi. The host acts as
soft access point, the guest connects directly; no router or public server is
involved. Host runs the ball physics and streams snapshots; the guest reports
only its paddle position. First to 7 points wins. Logic and protocol are covered
by host-side tests in `tests/`; on-device validation is still pending.
