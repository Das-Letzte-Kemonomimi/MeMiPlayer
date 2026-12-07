# MeMiPlayer Development & Release Guide

## Architecture Overview

- `src/engine/` — Playback engine abstraction (`IPlayerEngine`), `MpvPlayerEngine` (libmpv + OpenGL render context), `VideoWidget` (`QOpenGLWidget`), `FramePreviewer`, `MediaConverter`, `AudioSpectrumExtractor` (FFmpeg PCM + radix-2 FFT).
- `src/playlist/` — `MediaItem`, `PlaylistParser` (M3U/M3U8/PLS), `PlaylistModel`, `PlaylistManager` (shuffle/repeat/queue).
- `src/settings/` — `AppSettings` (`QSettings`), `ResumeHistoryStore` (JSON), `ShortcutManager`, `I18nManager` (PL/EN), `ThemeManager` (Dark/Light QSS).
- `src/ui/` — `MainWindow`, `PlayerControlsBar`, `SeekPreviewSlider`, `PlaylistPanel`, `AudioVisualizerWidget`, and feature dialogs.
- `src/app/` — `CliParser` and `main.cpp`.

## Branching & CI/CD Workflow (1:1 with Auralune)

- **`dev`**: Active integration branch (`X.Y.Z-dev` in `VERSION`). Pushes and PRs trigger `lint-and-validate` + `cpp-build-test`. Manual `workflow_dispatch` builds and publishes the rolling `dev-build` AppImage + portable `.tar.gz` pre-release.
- **`main`**: Stable release branch (`X.Y.Z` in `VERSION`). Merging a prepared release to `main` validates `packaging/check-release-content.sh`, builds AppImage + `.deb` + portable `.tar.gz` + `SHA256SUMS`, and publishes the GitHub Release `vX.Y.Z`.
