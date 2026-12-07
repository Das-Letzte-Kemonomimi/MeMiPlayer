# Third-Party Licenses & Dependencies

MeMiPlayer is licensed under **GNU GPL v3.0 or later** (`GPL-3.0-or-later`), ensuring full compatibility with GPL-enabled builds of FFmpeg and libmpv as well as Qt 6.

## Core Runtime Dependencies

| Component | License | Role in MeMiPlayer | Notes |
|---|---|---|---|
| **Qt 6** (`Core`, `Gui`, `Widgets`, `OpenGLWidgets`, `Network`, `Svg`, `Test`) | LGPL-3.0 / GPL-3.0 | Cross-platform UI, OpenGL video viewport, settings, networking, unit test runner | Dynamically linked on Linux/Windows/macOS |
| **libmpv** | GPL-2.0+ / LGPL-2.1+ | Playback engine, OpenGL render API, hardware decoding, subtitle rendering (`libass`), audio filters, `yt-dlp` hook | Built against FFmpeg; GPLv2+ when using GPL FFmpeg/libmpv features |
| **FFmpeg** (`libavcodec`, `libavformat`, `libswscale`, `libswresample`, `ffmpeg` CLI) | LGPL-2.1+ or GPL-2.0+/GPL-3.0 | Codec & container demuxing/decoding, frame preview extraction, audio PCM visualization feed, stream conversion/recording | Distribution with `--enable-gpl` (e.g. x264/x265) requires GPL compliance; LGPL-only builds omit GPL encoders |
| **yt-dlp** *(optional runtime)* | The Unlicense | Resolving YouTube and 1000+ web streaming URLs | Invoked out-of-process / via libmpv `ytdl_hook` |

## FFmpeg Licensing Notice (LGPL vs GPL)

- **LGPL builds**: If you redistribute MeMiPlayer dynamically linked against LGPL-only FFmpeg and LGPL-only libmpv builds (without `--enable-gpl` / `--enable-nonfree`), recipients may relink FFmpeg/libmpv under LGPL-2.1+ / LGPL-3.0.
- **GPL builds (recommended full-featured bundles)**: Most Linux/Windows/macOS FFmpeg packages include GPL components (`libx264`, `libx265`, `libass` / `libdvdcss` runtime hooks, etc.), which turns the combined work into **GPL v3**. MeMiPlayer's `GPL-3.0-or-later` license explicitly accommodates this.
- **Non-free codecs**: Do NOT enable `--enable-nonfree` (e.g. `libfdk_aac`) in distributable binaries.
