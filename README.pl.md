<div align="center">
  <p>
    <a href="README.md">🇬🇧 English</a> &nbsp;|&nbsp; <strong>🇵🇱 Polski</strong>
  </p>

  <img src="docs/media/banner.png" alt="MeMiPlayer — Baner uniwersalnego odtwarzacza multimediów" width="880" />

  <h1>MeMiPlayer 🎬🎧</h1>
  <p><strong>Lekki, szybki, wieloplatformowy odtwarzacz multimedialny (Windows, Linux, macOS) napisany w C++20, Qt 6 i libmpv/FFmpeg — odtwarza praktycznie każdy format audio, wideo, płyt, napisów i strumieni sieciowych bez instalowania zewnętrznych kodeków.</strong></p>

  <p>
    <a href="https://github.com/Das-Letzte-Kemonomimi/MeMiPlayer/releases/tag/v1.0.0"><img src="https://img.shields.io/badge/wydanie-v1.0.0-7c5cff.svg?style=for-the-badge" alt="Wydanie v1.0.0" /></a>
    <a href="LICENSE"><img src="https://img.shields.io/badge/licencja-GPL--3.0--or--later-38bdf8.svg?style=for-the-badge" alt="Licencja GPL-3.0-or-later" /></a>
    <a href="#"><img src="https://img.shields.io/badge/platforma-Windows_%7C_Linux_%7C_macOS-34d399.svg?style=for-the-badge" alt="Platforma" /></a>
    <a href="#"><img src="https://img.shields.io/badge/stos-C%2B%2B20_%7C_Qt_6-41cd52.svg?style=for-the-badge" alt="C++20 Qt 6" /></a>
    <a href="#"><img src="https://img.shields.io/badge/silnik-libmpv_%7C_FFmpeg-f59e0b.svg?style=for-the-badge" alt="libmpv FFmpeg" /></a>
  </p>

  <p>
    <a href="#gallery"><b>Galeria</b></a> ·
    <a href="#quick-install"><b>Szybka instalacja</b></a> ·
    <a href="#features"><b>Funkcje</b></a> ·
    <a href="#formats"><b>Formaty</b></a> ·
    <a href="#build"><b>Budowanie i pakowanie</b></a> ·
    <a href="#architecture"><b>Architektura</b></a> ·
    <a href="#license"><b>Licencja</b></a>
  </p>

  <br />

  <img src="docs/media/screenshot_visualizer.png" alt="MeMiPlayer w ciemnym motywie glassmorphism z wizualizatorem FFT i kolejką odtwarzania" width="840" />
  <br />
  <sub><b>Obsydianowy interfejs Glassmorphism i wizualizator FFT na żywo:</b> półprzezroczyste karty z fioletowo-cyjanowym podświetleniem, bezstratne odtwarzanie FLAC z 32-pasmowym analizatorem widma FFT, odbiciem lustrzanym, kolejką odtwarzania, szybkim przyciskiem konwersji oraz akceleracją sprzętową libmpv.</sub>
</div>

---

<a id="gallery"></a>
## 📸 Zrzuty ekranu i galeria interfejsu

<table>
  <tr>
    <td align="center" width="50%">
      <img src="docs/media/screenshot_light_theme.png" alt="MeMiPlayer w jasnym motywie glassmorphism z kolejką odtwarzania" width="100%" />
      <br /><sub><b>Jasny motyw Glassmorphism i kolejka:</b> natychmiastowe przełączanie między domyślnym ciemnym motywem a jasnym szkłem oraz językiem polskim i angielskim.</sub>
    </td>
    <td align="center" width="50%">
      <img src="docs/media/screenshot_convert.png" alt="Wieloformatowy konwerter wideo i audio z szybkimi presetami" width="100%" />
      <br /><sub><b>Konwerter 15 formatów Wideo i Audio:</b> szybkie przełączniki i presety (MP4 H.264/HEVC, MKV Copy/AV1, WebM VP9, ProRes, GIF, MP3, AAC, FLAC, Opus, OGG, WAV, ALAC) oraz 3 profile jakości.</sub>
    </td>
  </tr>
  <tr>
    <td align="center" width="50%">
      <img src="docs/media/screenshot_equalizer.png" alt="10-pasmowy equalizer graficzny i normalizacja głośności" width="100%" />
      <br /><sub><b>10-pasmowy equalizer i normalizacja:</b> precyzyjne pasma ISO (31 Hz–16 kHz), presety brzmieniowe oraz dynamiczna normalizacja głośności (<code>dynaudnorm</code>).</sub>
    </td>
    <td align="center" width="50%">
      <img src="docs/media/screenshot_video_effects.png" alt="Okno filtrów wideo i proporcji obrazu" width="100%" />
      <br /><sub><b>Filtry wideo i korekcja obrazu:</b> regulacja jasności, kontrastu i nasycenia w czasie rzeczywistym, usuwanie przeplotu (deinterlacing) oraz zmiana proporcji obrazu.</sub>
    </td>
  </tr>
  <tr>
    <td align="center" width="50%">
      <img src="docs/media/screenshot_formats.png" alt="Inspektor obsługiwanych formatów i kodeków" width="100%" />
      <br /><sub><b>Inspektor formatów i kodeków na żywo:</b> przeszukiwalna lista wszystkich dekoderów oraz kontenerów/demukserów FFmpeg/libmpv pod <i>Pomoc → Obsługiwane formaty i kodeki</i>.</sub>
    </td>
    <td align="center" width="50%">
      <img src="docs/media/screenshot_settings.png" alt="Okno ustawień akceleracji sprzętowej i skrótów klawiszowych" width="100%" />
      <br /><sub><b>Ustawienia silnika i skrótów:</b> wybór akceleracji sprzętowej (DXVA2 / D3D11VA / VAAPI / VDPAU / VideoToolbox / NVDEC), zapamiętywanie pozycji oraz edytor skrótów klawiszowych.</sub>
    </td>
  </tr>
</table>

---

<a id="quick-install"></a>
## ⚡ Szybka instalacja (Linux)

```bash
# Kanał stabilny (instalacja bez roota w ~/.local, tworzy launcher `memiplayer` i wpis w menu)
curl -fsSL https://raw.githubusercontent.com/Das-Letzte-Kemonomimi/MeMiPlayer/main/install.sh | bash

# Kanał rozwojowy (instaluje się równolegle jako `memiplayer-dev`)
curl -fsSL https://raw.githubusercontent.com/Das-Letzte-Kemonomimi/MeMiPlayer/dev/install.sh | bash -s -- --dev

# Czysta deinstalacja wybranego kanału (zachowuje ustawienia użytkownika)
memiplayer --uninstall
memiplayer-dev --uninstall
```

---

<a id="features"></a>
## ✨ Najważniejsze funkcje

- **Uniwersalny silnik (`libmpv` + `FFmpeg`)**: Odtwarzanie niemal każdego pliku wideo, audio, obrazu płyty, animacji oraz strumieni sieciowych bez doinstalowywania kodeków.
- **Aktualizacje i historia zmian w aplikacji (`AppUpdater`)**: Przycisk **Aktualizacje** w nagłówku oraz zakładka *Ustawienia → Aktualizacje i zmiany* sprawdzają wydania GitHub (`stable` i `dev-build`), pobierają AppImage z weryfikacją SHA-256 i ELF oraz uruchamiają ponownie jednym kliknięciem.
- **Akceleracja sprzętowa**: `D3D11VA` / `DXVA2` (Windows), `VAAPI` / `VDPAU` (Linux), `VideoToolbox` (macOS) oraz `NVDEC` (NVIDIA) z automatycznym bezpiecznym fallbackiem programowym.
- **Nawigacja, przewijanie i skróty klawiszowe**: `←` / `→` (`-10 s` / `+10 s`), `Shift+←` / `Shift+→` (`-3 s` / `+3 s`), `Ctrl+←` / `Ctrl+→` (`-30 s` / `+30 s`), `↑` / `↓` (`±5%` głośności), podgląd klatek na pasku postępu, znaczniki rozdziałów, prędkość (`0.25x–4.0x`) z zachowaniem wysokości dźwięku oraz zapamiętywanie pozycji.
- **DSP Audio i Wideo**: 10-pasmowy equalizer graficzny + normalizacja głośności, downmix dźwięku przestrzennego, filtry jasności/kontrastu/nasycenia/deinterlacingu/proporcji oraz zrzuty ekranu PNG.
- **Napisy i synchronizacja**: Automatyczne wykrywanie zewnętrznych napisów (`sub-auto=all`), wybór ścieżki, zmiana czcionki, rozmiaru, koloru oraz korekcja opóźnienia napisów i dźwięku.
- **Playlisty i kolejka**: Odczyt/zapis **M3U, M3U8, PLS, XSPF** oraz odczyt **CUE, ASX, WPL**; zmiana kolejności, „Odtwórz jako następny”, tryb losowy, powtarzanie (Wył. / Lista / Utwór), drag & drop, flagi CLI i skojarzenia MIME (`.desktop`).
- **Funkcje dodatkowe (Etap 2)**: Wizualizator widma FFT w czasie rzeczywistym, interfejs glassmorphism (Ciemny/Jasny), streaming URL i YouTube przez `yt-dlp`, szybki konwerter 15 formatów Wideo/Audio (`MP4 H.264/HEVC`, `MKV Copy/AV1`, `WebM VP9`, `ProRes`, `GIF`, `MP3`, `AAC`, `FLAC`, `Opus`, `OGG`, `WAV`, `ALAC`) z profilami jakości, konfigurowalne skróty klawiszowe oraz interfejs Polski/Angielski (`I18nManager`).
- **Tryby okna**: Pełny ekran z automatycznie ukrywanym paskiem sterowania, tryb zawsze na wierzchu oraz kompaktowy tryb Mini-Playera.

---

<a id="formats"></a>
## 🎞️ Obsługiwane formaty

| Kategoria | Formaty i protokoły |
|---|---|
| **Wideo i kontenery** | MP4, MKV, MK3D, WebM, AVI, MOV, FLV, F4V, TS, M2TS, MTS, MPG, MPEG, VOB, WMV, ASF, RM/RMVB, OGV/OGM, 3GP/3G2, MXF, WTV, DVR-MS, DV, BIK, SWF, surowe strumienie H.264/H.265/HEVC/AV1/Y4M |
| **Kodeki wideo** | H.264, H.265/HEVC, AV1, VP8, VP9, MPEG-1/2/4, WMV, ProRes, DivX/Xvid, RealVideo, MJPEG |
| **Audio, Hi-Res i Retro** | MP3, AAC, FLAC, OGG/Vorbis, Opus, WAV, WMA, ALAC, AC3, E-AC3, AC4, TrueHD, MLP, DTS/DTS-HD, APE, WavPack, TTA, TAK, Musepack, DSD (`DSF`/`DFF`), MIDI, formaty trackerowe/chiptune (`MOD`/`XM`/`S3M`/`IT`/`VGM`/`SPC`/`NSF`/`SID`) |
| **Napisy** | SRT, ASS/SSA, VTT, SUB/IDX, SUP (PGS), SMI/SAMI, LRC, TTML/DFXP, ścieżki wbudowane w MKV/MP4 |
| **Playlisty** | M3U, M3U8, PLS, XSPF, CUE, ASX/WAX/WVX, WPL |
| **Strumienie i płyty** | HTTP/HTTPS, HLS, DASH, RTSP, RTMP, RTP, UDP, MMS, YouTube/serwisy wideo przez `yt-dlp`, DVD (`dvd://`, `.iso`, `VIDEO_TS`), Blu-ray (`bd://`, `.iso`, `BDMV`), Audio CD (`cdda://`) |

---

<a id="build"></a>
## 🛠️ Budowanie i pakowanie (instalatory)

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
Pakowanie na Linuksie:
- **AppImage**: `bash packaging/appimage/build-appimage.sh`
- **Przenośne archiwum `.tar.gz`**: `bash packaging/portable/build-portable.sh dist/MeMiPlayer_1.0.0_amd64.AppImage dist 1.0.0`
- **Paczka `.deb`**: `cpack --config build/CPackConfig.cmake -G DEB`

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
## 🧱 Architektura

- `src/engine/` — `IPlayerEngine`, `MpvPlayerEngine` (libmpv + kontekst OpenGL), `VideoWidget`, `FramePreviewer`, `MediaConverter`, `AudioSpectrumExtractor` (FFmpeg PCM + FFT radix-2)
- `src/playlist/` — `MediaItem`, `PlaylistParser` (M3U/M3U8/PLS/XSPF/CUE/ASX/WPL), `PlaylistModel`, `PlaylistManager`
- `src/settings/` — `AppSettings` (`QSettings`), `AppUpdater` (GitHub Releases + weryfikacja SHA-256 i samoaktualizacja AppImage), `ResumeHistoryStore` (JSON), `ShortcutManager`, `I18nManager` (PL/EN), `ThemeManager` (Dark/Light QSS)
- `src/ui/` — `MainWindow`, `PlayerControlsBar`, `SeekPreviewSlider`, `PlaylistPanel`, `AudioVisualizerWidget`, `FormatsDialog` oraz okna DSP/Ustawień
- `src/app/` — `CliParser` i `main.cpp`
- `tests/` — testy jednostkowe `Qt6::Test` (`test_playlist_parser`, `test_playlist_manager`, `test_settings_resume`, `test_cli_i18n`)

Szczegóły workflow `dev` / `main` oraz CI/CD opisano w [DEVELOPMENT.md](DEVELOPMENT.md).

---

<a id="license"></a>
## 📜 Licencja

Projekt udostępniany jest na licencji **GNU GPL v3.0 or later** ([LICENSE](LICENSE)). Informacje o licencjach zależności (Qt 6, libmpv, FFmpeg LGPL/GPL, `yt-dlp`) znajdują się w [THIRD_PARTY_LICENSES.md](THIRD_PARTY_LICENSES.md).
