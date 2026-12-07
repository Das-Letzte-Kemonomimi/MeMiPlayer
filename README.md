<div align="center">
  <p>
    <strong>🇬🇧 English</strong> &nbsp;|&nbsp; <a href="README.pl.md">🇵🇱 Polski</a>
  </p>

  <img src="docs/media/banner.png" alt="MeMiPlayer — Universal Cross-Platform Media Player Banner" width="880" />

  <h1>MeMiPlayer 🎬🎧</h1>
  <p><strong>A lightweight, fast, cross-platform universal media player (Windows, Linux, macOS) powered by C++20, Qt 6, and libmpv/FFmpeg — plays virtually every audio, video, disc, subtitle, and network stream out of the box.</strong></p>

  <p>
    <a href="https://github.com/Das-Letzte-Kemonomimi/MeMiPlayer/releases/tag/v1.0.0"><img src="https://img.shields.io/badge/release-v1.0.0-7c5cff.svg?style=for-the-badge" alt="Release v1.0.0" /></a>
    <a href="LICENSE"><img src="https://img.shields.io/badge/license-GPL--3.0--or--later-38bdf8.svg?style=for-the-badge" alt="License GPL-3.0-or-later" /></a>
    <a href="#"><img src="https://img.shields.io/badge/platform-Windows_%7C_Linux_%7C_macOS-34d399.svg?style=for-the-badge" alt="Platform" /></a>
    <a href="#"><img src="https://img.shields.io/badge/stack-C%2B%2B20_%7C_Qt_6-41cd52.svg?style=for-the-badge" alt="C++20 Qt 6" /></a>
    <a href="#"><img src="https://img.shields.io/badge/engine-libmpv_%7C_FFmpeg-f59e0b.svg?style=for-the-badge" alt="libmpv FFmpeg" /></a>
  </p>

  <p>
    <a href="#gallery"><b>Gallery</b></a> ·
    <a href="#quick-install"><b>Quick Install</b></a> ·
    <a href="#features"><b>Features</b></a> ·
    <a href="#formats"><b>Formats</b></a> ·
    <a href="#build"><b>Build &amp; Packaging</b></a> ·
    <a href="#architecture"><b>Architecture</b></a> ·
    <a href="#license"><b>License</b></a>
  </p>

  <br />

  <img src="docs/media/screenshot_visualizer.png" alt="MeMiPlayer Dark Obsidian Glassmorphism Theme with Real-Time 32-Band FFT Audio Visualizer and Playback Queue" width="840" />
  <br />
  <sub><b>Obsidian Glassmorphism UI &amp; Real-Time FFT Visualizer:</b> Frosted translucent panels with purple/cyan ambient glows, Hi-Res FLAC playback with 32-band logarithmic FFT spectrum bars, mirrored reflection, playback queue sidebar, quick convert button, and hardware-accelerated libmpv backend.</sub>
</div>

---

<a id="gallery"></a>
## 📸 Screenshots & Interface Gallery

<table>
  <tr>
    <td align="center" width="50%">
      <img src="docs/media/screenshot_light_theme.png" alt="MeMiPlayer Light Glassmorphism Theme and Playback Queue" width="100%" />
      <br /><sub><b>Light Glassmorphism Theme &amp; Queue:</b> Instant live switching between Obsidian Dark (default) and Frosted Light themes with Polish &amp; English localization.</sub>
    </td>
    <td align="center" width="50%">
      <img src="docs/media/screenshot_convert.png" alt="Multi-Format Video & Audio Converter Dialog with Quick Preset Chips" width="100%" />
      <br /><sub><b>15-Format Video &amp; Audio Converter:</b> One-click format chips &amp; presets (MP4 H.264/HEVC, MKV Copy/AV1, WebM VP9, ProRes, GIF, MP3, AAC, FLAC, Opus, OGG, WAV, ALAC) with Fast/Balanced/High quality profiles.</sub>
    </td>
  </tr>
  <tr>
    <td align="center" width="50%">
      <img src="docs/media/screenshot_equalizer.png" alt="10-Band Graphic Equalizer and Volume Normalization" width="100%" />
      <br /><sub><b>10-Band Graphic Equalizer &amp; Normalizer:</b> Real-time ISO band shaping (31 Hz–16 kHz), presets, and dynamic volume normalization (<code>dynaudnorm</code>).</sub>
    </td>
    <td align="center" width="50%">
      <img src="docs/media/screenshot_video_effects.png" alt="Video Filters and Aspect Ratio Dialog" width="100%" />
      <br /><sub><b>Video Filters &amp; Aspect Control:</b> Live brightness, contrast, saturation sliders, deinterlacing toggle, and aspect ratio overrides.</sub>
    </td>
  </tr>
  <tr>
    <td align="center" width="50%">
      <img src="docs/media/screenshot_formats.png" alt="Supported Formats & Codecs Inspector" width="100%" />
      <br /><sub><b>Live Format &amp; Codec Inspector:</b> Searchable runtime list of every FFmpeg/libmpv decoder and container/demuxer under <i>Help → Supported Formats &amp; Codecs</i>.</sub>
    </td>
    <td align="center" width="50%">
      <img src="docs/media/screenshot_settings.png" alt="Settings, Hardware Acceleration, and Shortcuts Dialog" width="100%" />
      <br /><sub><b>Engine &amp; Shortcut Settings:</b> Hardware decoding selection (DXVA2 / D3D11VA / VAAPI / VDPAU / VideoToolbox / NVDEC), resume memory, and customizable hotkeys.</sub>
    </td>
  </tr>
</table>

---

<a id="quick-install"></a>
## ⚡ Quick Install (Linux)

```bash
# Stable release channel (rootless install to ~/.local, creates `memiplayer` launcher + desktop entry)
curl -fsSL https://raw.githubusercontent.com/Das-Letzte-Kemonomimi/MeMiPlayer/main/install.sh | bash

# Rolling development channel (side-by-side as `memiplayer-dev`)
curl -fsSL https://raw.githubusercontent.com/Das-Letzte-Kemonomimi/MeMiPlayer/dev/install.sh | bash -s -- --dev

# Uninstall either channel cleanly (keeps user config)
memiplayer --uninstall
memiplayer-dev --uninstall
```

---

<a id="features"></a>
## ✨ Key Features

- **Universal Playback Engine (`libmpv` + `FFmpeg`)**: Plays virtually any video, audio, disc, animated image, or network stream without external codec packs.
- **In-App Updates & Changelog (`AppUpdater`)**: Header **Updates** button + *Settings → Updates & Changelog* checks GitHub Releases (`stable` vs rolling `dev-build`), downloads AppImage updates with SHA-256 + ELF verification, and restarts in one click.
- **Hardware Acceleration**: `D3D11VA` / `DXVA2` (Windows), `VAAPI` / `VDPAU` (Linux), `VideoToolbox` (macOS), and `NVDEC` (NVIDIA) with safe software fallback.
- **Transport, Seeking & Intuitive Hotkeys**: `Left` / `Right` (`-10s` / `+10s`), `Shift+Left` / `Shift+Right` (`-3s` / `+3s`), `Ctrl+Left` / `Ctrl+Right` (`-30s` / `+30s`), `Up` / `Down` (`±5%` volume), hover frame thumbnail previews, chapter markers, pitch-preserving speed (`0.25x–4.0x`), and resume memory.
- **Audio & Video DSP**: 10-band graphic equalizer + dynamic volume normalization, surround multichannel downmix, brightness/contrast/saturation/deinterlacing/aspect ratio filters, and PNG screenshots.
- **Subtitles & Sync**: Auto-loading external subtitles (`sub-auto=all`), track switcher, font family/size/color customization, plus subtitle & audio delay offsets.
- **Playlists & Queue**: Read/write **M3U, M3U8, PLS, XSPF** and read **CUE, ASX, WPL**; queue reordering, Play Next, shuffle, repeat (Off / All / One), drag & drop, CLI flags, and `.desktop` MIME associations.
- **Stage 2 Extras**: Real-time 32-band FFT audio visualizer, glassmorphism Dark/Light UI, network & YouTube streaming via `yt-dlp`, quick 15-format FFmpeg Video/Audio converter (`MP4 H.264/HEVC`, `MKV Copy/AV1`, `WebM VP9`, `ProRes`, `GIF`, `MP3`, `AAC`, `FLAC`, `Opus`, `OGG`, `WAV`, `ALAC`) with quality presets, configurable keyboard shortcuts, and Polish/English UI (`I18nManager`).
- **Window Modes**: Fullscreen with auto-hiding HUD controls, Always-on-Top, and compact Mini-Player mode.

---

<a id="formats"></a>
## 🎞️ Supported Formats

| Category | Formats & Protocols |
|---|---|
| **Video & Containers** | MP4, MKV, MK3D, WebM, AVI, MOV, FLV, F4V, TS, M2TS, MTS, MPG, MPEG, VOB, WMV, ASF, RM/RMVB, OGV/OGM, 3GP/3G2, MXF, WTV, DVR-MS, DV, BIK, SWF, raw H.264/H.265/HEVC/AV1/Y4M |
| **Video Codecs** | H.264, H.265/HEVC, AV1, VP8, VP9, MPEG-1/2/4, WMV, ProRes, DivX/Xvid, RealVideo, MJPEG |
| **Audio & Hi-Res / Retro** | MP3, AAC, FLAC, OGG/Vorbis, Opus, WAV, WMA, ALAC, AC3, E-AC3, AC4, TrueHD, MLP, DTS/DTS-HD, APE, WavPack, TTA, TAK, Musepack, DSD (`DSF`/`DFF`), MIDI, Tracker/Chiptune (`MOD`/`XM`/`S3M`/`IT`/`VGM`/`SPC`/`NSF`/`SID`) |
| **Subtitles** | SRT, ASS/SSA, VTT, SUB/IDX, SUP (PGS), SMI/SAMI, LRC, TTML/DFXP, embedded MKV/MP4 tracks |
| **Playlists** | M3U, M3U8, PLS, XSPF, CUE, ASX/WAX/WVX, WPL |
| **Streams & Discs** | HTTP/HTTPS, HLS, DASH, RTSP, RTMP, RTP, UDP, MMS, YouTube/web via `yt-dlp`, DVD (`dvd://`, `.iso`, `VIDEO_TS`), Blu-ray (`bd://`, `.iso`, `BDMV`), Audio CD (`cdda://`) |

---

<a id="build"></a>
## 🛠️ Build & Packaging Instructions

### Linux (Ubuntu / Debian / Arch Linux)
```bash
# Ubuntu / Debian
sudo apt install build-essential cmake ninja-build pkg-config qt6-base-dev qt6-svg-dev libgl1-mesa-dev libmpv-dev ffmpeg

# Arch Linux / CachyOS
sudo pacman -S base-devel cmake ninja qt6-base qt6-svg mpv ffmpeg

cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
./build/memiplayer
```
Linux packaging:
- **AppImage**: `bash packaging/appimage/build-appimage.sh`
- **Portable `.tar.gz`**: `bash packaging/portable/build-portable.sh dist/MeMiPlayer_1.0.0_amd64.AppImage dist 1.0.0`
- **`.deb` package**: `cpack --config build/CPackConfig.cmake -G DEB`

### Windows (MSVC + vcpkg)
```powershell
vcpkg install mpv:x64-windows
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release `
  -DCMAKE_TOOLCHAIN_FILE="$env:VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake" `
  -DCMAKE_PREFIX_PATH="C:/Qt/6.8.0/msvc2022_64"
cmake --build build --parallel
windeployqt build\memiplayer.exe
cpack --config build\CPackConfig.cmake -G NSIS
```

### macOS (Homebrew)
```bash
brew install cmake ninja qt@6 mpv ffmpeg
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="$(brew --prefix qt@6)"
cmake --build build --parallel
macdeployqt build/MeMiPlayer.app -dmg
```

---

<a id="architecture"></a>
## 🧱 Architecture

- `src/engine/` — `IPlayerEngine`, `MpvPlayerEngine` (libmpv + OpenGL render context), `VideoWidget`, `FramePreviewer`, `MediaConverter`, `AudioSpectrumExtractor` (FFmpeg PCM + radix-2 FFT)
- `src/playlist/` — `MediaItem`, `PlaylistParser` (M3U/M3U8/PLS/XSPF/CUE/ASX/WPL), `PlaylistModel`, `PlaylistManager`
- `src/settings/` — `AppSettings` (`QSettings`), `AppUpdater` (GitHub Releases + SHA-256 AppImage self-updater), `ResumeHistoryStore` (JSON), `ShortcutManager`, `I18nManager` (PL/EN), `ThemeManager` (Dark/Light QSS)
- `src/ui/` — `MainWindow`, `PlayerControlsBar`, `SeekPreviewSlider`, `PlaylistPanel`, `AudioVisualizerWidget`, `FormatsDialog`, and DSP/Settings dialogs
- `src/app/` — `CliParser` and `main.cpp`
- `tests/` — `Qt6::Test` suites (`test_playlist_parser`, `test_playlist_manager`, `test_settings_resume`, `test_cli_i18n`)

See [DEVELOPMENT.md](DEVELOPMENT.md) for the `dev` / `main` CI/CD release pipeline.

---

<a id="license"></a>
## 📜 License

MeMiPlayer is licensed under **GNU GPL v3.0 or later** ([LICENSE](LICENSE)). See [THIRD_PARTY_LICENSES.md](THIRD_PARTY_LICENSES.md) for Qt 6, libmpv, FFmpeg (LGPL/GPL), and `yt-dlp` details.
