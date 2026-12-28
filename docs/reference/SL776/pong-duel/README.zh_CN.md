<p align="right">
  <strong>简体中文</strong> · <a href="README.md">English</a>
</p>

# 双人 Wi-Fi 乒乓对战

两台 FoloToy AI Passport 本地直连的乒乓游戏：主机开热点，客人直接加入，
不经过路由器，也不经过公网服务器。先得 7 分者胜。

## 发布信息

- 应用名：pong-duel
- 标题：双人 Wi-Fi 乒乓对战
- 描述：一台开热点、一台直连，本地实时对战，先得 7 分获胜。
- 源码地址：<https://github.com/SL776/AI->
- 固件：由 `./tools/validate.sh --firmware` 生成的合并完整 `.bin`（尚未编译）
- 硬件：ESP32-C3，240x320 竖屏，三个按键

## 当前状态

电脑上的游戏规则与协议测试已通过；真机编译、两台配对、提示音、电量显示、
断线提示尚未验证。
