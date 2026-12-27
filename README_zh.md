# AudioFix

[![English](https://img.shields.io/badge/English-informational?style=for-the-badge)](README.md)

> **注意：** 目前仅支持 **Windows** 平台

解决 MCBE 对 FMOD 的音频并发能力配置过低的问题 导致并发音符时出现声音被抢占的问题

---

## 播放通道限制

MCBE 初始化 FMOD 时硬编码了最大 `32` 个播放通道

如果并发几十个音符声音 超过通道上限后 部分声音就会被抢占

## FADPCM 解码器限制

MCBE 的音符盒音频全部使用 FADPCM 压缩格式 而 FMOD 默认只提供 `32` 路对应的并发解码能力

## 本 Mod 的实现

| 参数 | 原版 | AudioFix |
| --- | --- | --- |
| 最大播放通道 | 32 | 512 |
| 软件混音通道 | 64 | 256 |
| FADPCM 解码器 | 32 | 256 |

FMOD 本身完全有能力处理多音符并发 而原版配置限制了它的发挥

---

## 安装

LIP:

`lip install github.com/PuceLi/AudioFix`