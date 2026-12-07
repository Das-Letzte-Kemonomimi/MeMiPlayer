# MeMiPlayer

[![Wydanie](https://img.shields.io/badge/release-v1.0.0-7c5cff)](https://github.com/Das-Letzte-Kemonomimi/MeMiPlayer/releases/tag/v1.0.0)
[![Licencja: GPL-3.0-or-later](https://img.shields.io/badge/license-GPL--3.0--or--later-38bdf8)](LICENSE)
[![C++20](https://img.shields.io/badge/C%2B%2B-20-blue)](#)
[![Qt 6](https://img.shields.io/badge/UI-Qt%206-41cd52)](#)

**MeMiPlayer** to lekki, szybki, wieloplatformowy odtwarzacz multimedialny (Windows, Linux, macOS) napisany w **C++20** z użyciem **Qt 6** oraz **libmpv** (FFmpeg). Odtwarza praktycznie każdy format audio, wideo, napisów i strumieni sieciowych bez instalowania zewnętrznych kodeków.

> 🇬🇧 English documentation: [README.md](README.md)

---

## Najważniejsze funkcje

- **Uniwersalne kodeki i kontenery**: H.264, H.265/HEVC, AV1, VP8, VP9, MPEG-1/2/4, WMV, RealVideo, MXF, ProRes, DivX/Xvid; MP3, AAC, FLAC, OGG/Vorbis, Opus, WAV, WMA, ALAC, AC3, E-AC3, TrueHD, DTS/DTS-HD, APE, WavPack, DSD (`DSF`/`DFF`), formaty trackerowe/chiptune (`MOD`/`XM`/`S3M`/`IT`/`VGM`/`SPC`/`NSF`/`SID`), MIDI; MP4, MKV, AVI, MOV, WebM, FLV, TS/M2TS, OGG, obrazy ISO / DVD / Blu-ray (`VIDEO_TS`/`BDMV`), animowane GIF/APNG/WebP/AVIF.
- **Inspektor formatów i kodeków**: Wbudowana wyszukiwarka (`Pomoc → Obsługiwane formaty i kodeki`) pokazująca na żywo wszystkie aktywne dekodery i demuksery FFmpeg/libmpv.
- **Akceleracja sprzętowa**: `D3D11VA` / `DXVA2` (Windows), `VAAPI` / `VDPAU` (Linux), `VideoToolbox` (macOS), `NVDEC` (NVIDIA).
- **Napisy i synchronizacja**: SRT, ASS/SSA, VTT, SUB oraz napisy wbudowane w MKV; wybór czcionki, rozmiaru, koloru, opóźnienia napisów i audio.
- **Nawigacja i odtwarzanie**: Pasek postępu z podglądem klatki i znacznikami rozdziałów, prędkość `0.25x–4.0x` z zachowaniem wysokości dźwięku, zapamiętywanie ostatniej pozycji filmu.
- **Equalizer i filtry wideo**: 10-pasmowy equalizer graficzny z normalizacją głośności, jasność, kontrast, nasycenie, deinterlacing i proporcje obrazu.
- **Playlisty i system**: Zapis/odczyt M3U, M3U8, PLS, XSPF oraz odczyt CUE, ASX, WPL; kolejkowanie, tryb losowy i powtarzania, drag & drop, argumenty CLI, skojarzenia plików (`.desktop`).
- **Funkcje dodatkowe (Etap 2)**: Wizualizator audio FFT w czasie rzeczywistym, odtwarzanie URL / YouTube przez `yt-dlp`, konwerter i rejestrator strumieni FFmpeg, edytor skrótów klawiszowych, motywy Ciemny/Jasny oraz interfejs Polski/Angielski.

---

## Budowanie i pakowanie

Instrukcje krok po kroku dla Linux, Windows i macOS znajdują się w [DEVELOPMENT.md](DEVELOPMENT.md) oraz w skryptach `packaging/`.

### Szybka instalacja na Linuksie
```bash
# Kanał stabilny
curl -fsSL https://raw.githubusercontent.com/Das-Letzte-Kemonomimi/MeMiPlayer/main/install.sh | bash

# Kanał rozwojowy (dev)
curl -fsSL https://raw.githubusercontent.com/Das-Letzte-Kemonomimi/MeMiPlayer/dev/install.sh | bash -s -- --dev
```

---

## Licencja

Projekt udostępniany na licencji **GNU GPL v3.0 or later** ([LICENSE](LICENSE)). Szczegóły zależności (Qt 6, libmpv, FFmpeg LGPL/GPL, yt-dlp) opisano w [THIRD_PARTY_LICENSES.md](THIRD_PARTY_LICENSES.md).
