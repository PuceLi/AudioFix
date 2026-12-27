# AudioFix

[![中文](https://img.shields.io/badge/中文-informational?style=for-the-badge)](README_zh.md)

> **Note:** Currently only supports the **Windows** platform.

Fixes an issue in MCBE where FMOD's audio concurrency is configured too low, causing sound channels to be stolen/cut off when playing simultaneous note block sounds.

---

## Playback Channel Limit

When MCBE initializes FMOD, it hardcodes a maximum of `32` playback channels.

If dozens of notes play simultaneously and exceed this channel limit, some sounds will be stolen (cut off).

## FADPCM Decoder Limit

All note block audio in MCBE uses the FADPCM compression format, and FMOD only provides `32` concurrent decoding channels by default.

## Mod Implementation

| Parameter | Vanilla | AudioFix |
| --- | --- | --- |
| Max Playback Channels | 32 | 512 |
| Software Mixing Channels | 64 | 256 |
| FADPCM Decoders | 32 | 256 |

FMOD itself is fully capable of handling high note concurrency; it is simply held back by the vanilla configuration.

---

## Install

LIP:

`lip install github.com/PuceLi/AudioFix`