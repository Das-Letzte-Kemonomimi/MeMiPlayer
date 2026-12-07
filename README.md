# MeMiPlayer

[![Release](https://img.shields.io/badge/release-v1.0.0-7c5cff)](https://github.com/Das-Letzte-Kemonomimi/MeMiPlayer/releases/tag/v1.0.0)
[![License: GPL-3.0-or-later](https://img.shields.io/badge/license-GPL--3.0--or--later-38bdf8)](LICENSE)
[![C++20](https://img.shields.io/badge/C%2B%2B-20-blue)](#)
[![Qt 6](https://img.shields.io/badge/UI-Qt%206-41cd52)](#)

**MeMiPlayer** is a lightweight, fast, cross-platform universal desktop media player (Windows, Linux, macOS) built with **C++20**, **Qt 6**, and **libmpv** (FFmpeg-backed). It plays virtually every video, audio, subtitle, and network stream format out of the box without installing external codec packs.

> 🇵🇱 Polska wersja dokumentacji: [README.pl.md](README.pl.md)

---

## Key Features

- **Universal Playback**: H.264, H.265/HEVC, AV1, VP8, VP9, MPEG-1/2/4, WMV, RealVideo, MXF, ProRes, DivX/Xvid; MP3, AAC, FLAC, OGG/Vorbis, Opus, WAV, WMA, ALAC, AC3, E-AC3, TrueHD, DTS/DTS-HD, APE, WavPack, DSD (`DSF`/`DFF`), Tracker/Chiptune (`MOD`/`XM`/`S3M`/`IT`/`VGM`/`SPC`/`NSF`/`SID`), MIDI; MP4, MKV, AVI, MOV, WebM, FLV, TS/M2TS, OGG, ISO/DVD/Blu-ray (`VIDEO_TS`/`BDMV`), animated GIF/APNG/WebP/AVIF.
- **Format & Codec Inspector**: Built-in searchable dialog (`Help → Supported Formats & Codecs`) listing every active FFmpeg/libmpv decoder and demuxer at runtime.
- **Hardware Acceleration**: `d3d11va` / `dxva2` (Windows), `vaapi` / `vdpau` (Linux), `videotoolbox` (macOS), `nvdec` (NVIDIA).
- **Subtitles & Sync**: SRT, ASS/SSA, VTT, SUB, embedded MKV subtitles; font family, size, color, delay offset, audio delay offset.
- **Transport & Seeking**: Seek bar with hover frame preview thumbnails and chapter markers, pitch-preserving playback speed (`0.25x–4.0x`), resume last playback position.
- **Audio & Video DSP**: 10-band graphic equalizer + dynamic volume normalization, brightness/contrast/saturation/deinterlacing/aspect ratio controls.
- **Playlists & Queue**: Read/write M3U, M3U8, PLS, XSPF; read CUE, ASX, WPL; shuffle, repeat (Off / All / One), drag & drop, CLI arguments, desktop file associations.
- **Stage 2 Extras**: Real-time 32-band FFT audio visualizer, network & YouTube streaming via `yt-dlp`, FFmpeg stream recording/conversion dialog, configurable shortcuts, Dark/Light themes, Polish & English UI.

---

## Build Instructions

### Linux (Ubuntu / Debian / Arch)
```bash
# Ubuntu / Debian
sudo apt install build-essential cmake ninja-build pkg-config qt6-base-dev qt6-svg-dev libgl1-mesa-dev libmpv-dev ffmpeg

# Arch Linux
sudo pacman -S base-devel cmake ninja qt6-base qt6-svg mpv ffmpeg

cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

### Windows (MSVC + vcpkg)
```powershell
vcpkg install mpv:x64-windows
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_TOOLCHAIN_FILE="$env:VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake" -DCMAKE_PREFIX_PATH="C:/Qt/6.8.0/msvc2022_64"
cmake --build build --parallel
windeployqt build\memiplayer.exe
```

### macOS (Homebrew)
```bash
brew install cmake ninja qt@6 mpv ffmpeg
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="$(brew --prefix qt@6)"
cmake --build build --parallel
macdeployqt build/MeMiPlayer.app -dmg
```

---

## Licensing

MeMiPlayer is licensed under **GNU GPL v3.0 or later** ([LICENSE](LICENSE)). See [THIRD_PARTY_LICENSES.md](THIRD_PARTY_LICENSES.md) for Qt 6, libmpv, FFmpeg (LGPL/GPL), and `yt-dlp` details.
