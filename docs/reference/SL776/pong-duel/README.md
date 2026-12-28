<p align="right">
  <a href="README.zh_CN.md">简体中文</a> · <strong>English</strong>
</p>

# Pong Duel

Two-device local Wi-Fi Pong for the FoloToy AI Passport. The host opens a soft
access point, the guest connects directly; no router or public server is
involved. First to 7 points wins.

## Publish information

- App name: pong-duel
- Title (en): Two-device Wi-Fi Pong Duel
- Description (en): Host hotspot, guest direct-connect, real-time local Pong; first to 7 wins.
- Source: <https://github.com/SL776/AI->
- Firmware: merged full `.bin` produced by `./tools/validate.sh --firmware` (not built yet)
- Hardware: ESP32-C3, 240x320 panel, three buttons

## Status

Host-side game model and protocol tests pass. On-device compilation, pairing,
audio, battery display, and disconnect handling are still unverified.
