# Audyt techniczny projektu MeMiPlayer (`dev`)

Data audytu: `2026-12-07`  
Gałąź: `dev` (`0dd85bd`) • Wersja w `VERSION`: `1.0.1-dev`

---

## 1. Stos technologiczny i silnik odtwarzania

- **Język i framework UI**: **C++20** (`CMAKE_CXX_STANDARD 20`), **Qt 6** (`>= 6.4`, moduły `Core`, `Gui`, `Widgets`, `OpenGLWidgets`, `Network`, `Svg`, `Test`).
- **Silnik odtwarzania**: **libmpv** (`src/engine/MpvPlayerEngine.h/.cpp` implementujące abstrakcję `IPlayerEngine`) z renderowaniem wideo przez OpenGL (`VideoWidget` na bazie `QOpenGLWidget` + `mpv_render_context`).
  - Wybór `libmpv` jest trafny: zapewnia obsługę praktycznie wszystkich kodeków FFmpeg, dekodowania sprzętowego, renderingu napisów (`libass`), `ytdl_hook` oraz precyzyjnego seekowania przy niewielkim kodzie własnym.
- **Narzędzia towarzyszące**:
  - **FFmpeg CLI** uruchamiany asynchronicznie przez `QProcess` w:
    - `FramePreviewer` (ekstrakcja pojedynczych klatek PNG dla podglądu na pasku postępu),
    - `AudioSpectrumExtractor` (dekodowanie do mono PCM `11025 Hz` i własny radix-2 FFT dla 32 pasm wizualizatora),
    - `MediaConverter` (konwersja i nagrywanie strumieni w 15 profilach Wideo/Audio).
  - **yt-dlp** (opcjonalny w runtime, używany przez `libmpv` do rozwiązywania URL-i sieciowych).
- **System budowania i CI**: `CMakeLists.txt` (`>= 3.21`, Ninja/Make), 4 zestawy testów `Qt6::Test`, `.clang-format`, `scripts/run_all_tests.sh`, `scripts/changelog.py`, GitHub Actions (`.github/workflows/ci.yml` — obecnie buduje i testuje wyłącznie Linux `ubuntu-24.04`).

---

## 2. Funkcje, które już działają

- **Rdzeń odtwarzania (`src/engine/`)**:
  - Odtwarzanie plików wideo/audio (ponad 120 rozszerzeń w `PlaylistManager::supportedMediaExtensions`), obrazów animowanych (`gif`, `webp`, `apng`, `avif`), płyt (`bd://`, `dvd://`, ISO) i strumieni HTTP/HLS/DASH/RTSP/RTMP/`yt-dlp`.
  - Akceleracja sprzętowa (`auto-safe`, `vaapi`, `vdpau`, `d3d11va`, `dxva2`, `videotoolbox`, `nvdec`, `no`) z możliwością zmiany w ustawieniach.
  - Kontrola odtwarzania: Play/Pause/Stop, seek absolutny/relatywny (`←`/`→` ±10 s, `Shift+←`/`→` ±3 s, `Ctrl+←`/`→` ±30 s), prędkość `0.25x–4.0x` z `audio-pitch-correction=yes`, głośność `0–150%` (`↑`/`↓` ±5%), wyciszenie, rozdziały i ścieżki audio/napisów.
  - Podgląd klatek na pasku postępu (`SeekPreviewSlider` + `FramePreviewer` z `QCache`) oraz znaczniki rozdziałów.
  - Filtry DSP: 10-pasmowy equalizer graficzny (`lavfi=[equalizer=...]`), normalizacja `dynaudnorm`, downmix wielokanałowy (`ad-lavc-downmix=yes`), jasność/kontrast/nasycenie/deinterlace/proporcje obrazu, zrzuty ekranu PNG.
  - Napisy: `sub-auto=all`, zewnętrzne pliki napisów, rozmiar, kolor, czcionka, opóźnienie napisów i opóźnienie dźwięku.
- **Playlisty i historia (`src/playlist/`, `src/settings/`)**:
  - Parser i zapis **M3U, M3U8, PLS, XSPF** oraz odczyt **CUE, ASX/WPL**.
  - Kolejka odtwarzania: dodawanie plików/folderów, `Play Next`, kolejność przyciskami `↑`/`↓`, tryb losowy, powtarzanie (`Off`/`All`/`One`), drag & drop plików/URL-i na okno wideo, flagi CLI (`CliParser`).
  - Zapamiętywanie ostatniej pozycji w `ResumeHistoryStore` (JSON, pomija początek `< 5 s` i koniec `>= 95%`, limit 500 wpisów).
- **UI, lokalizacja i aktualizacje (`src/ui/`, `src/settings/`)**:
  - Motywy Dark (domyślny) i Light w stylu glassmorphism (`ThemeManager`), tryby Fullscreen (auto-hide HUD), Always-on-Top i Mini-player, wizualizator FFT (`AudioVisualizerWidget`), konwerter mediów 15 formatów (`ConvertDialog`), inspektor kodeków/demukserów (`FormatsDialog`).
  - Dwujęzyczność PL/EN (`I18nManager`), edytor skrótów klawiszowych (`ShortcutManager`), updater GitHub Releases (`AppUpdater` + zakładka *Updates & Changelog* + przycisk w nagłówku) oraz skrypt `install.sh` dla Linuksa.

---

## 3. Funkcje niedokończone, zepsute lub brakujące

### Zepsute / niespójne na dzień audytu
1. **Awaria CTest na CI (`dev`)**: `TestSettingsResume::testAppUpdaterHelpers` wywołuje `AppUpdater::loadChangelog("data/changelog.json", ...)`, zakładając że CWD to katalog główny repo. W `ctest --test-dir build` katalogiem roboczym jest `build/`, przez co test nie znajduje pliku i kończy się porażką (`3/4 Passed, 1 Failed`), blokując automatyczną publikację `dev-build` (w efekcie `install.sh --dev` zwraca HTTP 404).
2. **Domyślny język aplikacji**: `AppSettings::language()` zwraca domyślnie `AppLanguage::Polish` zamiast `AppLanguage::English`.
3. **Brak wariantu 2 ikon i paska wersji z kanałem (`dev`/wersja)**: w `resources/icons/` istnieje tylko jedna ikona `memiplayer.svg`, brak przełącznika stylu ikony (`Line-Art` vs `Neon Glow`) oraz nagłówka z logo + badge'em wersji/kanału.
4. **Nieużywane/puste elementy struktury**: puste katalogi `packaging/windows/`, `packaging/macos/`, `resources/styles/`, `resources/translations/` oraz niepodpięty do `CMakeLists.txt` plik `resources/resources.qrc`.

### Brakujące funkcje względem docelowej specyfikacji
- **Odtwarzanie**: brak trybu **gapless** (`gapless-audio` + płynne kolejkowanie `append-play` zamiast przerywania przez `loadfile ... replace`).
- **Audio i wideo**: brak jawnego **HDR → SDR tone mapping**, **kompresora dynamiki** (`acompressor`), obsługi **ReplayGain / `loudnorm`**, oraz **obrotu (`video-rotate`) i skalowania/zoomu obrazu**.
- **Napisy**: brak opcjonalnego wyszukiwania napisów online (**OpenSubtitles** z kluczem API w ustawieniach).
- **Playlisty i biblioteka**: brak **przeciągania kolejności wierszy drag & drop** w `PlaylistPanel` (`InternalMove` na `PlaylistModel`) oraz brak **biblioteki mediów z miniaturami i tagami/okładkami ID3**.
- **Interfejs i system**: brak **Picture-in-Picture**, **gestów myszy/touchpada**, **systemowych klawiszy multimedialnych**, integracji **MPRIS (Linux) / SMTC (Windows) / Now Playing (macOS)** oraz zewnętrznych plików tłumaczeń (obecnie tłumaczenia są w C++ w `I18nManager`).
- **Zaawansowane i pakowanie**: brak **pętli / eksportu klipu A-B** i szybkiego **nagrywania fragmentu** bezpośrednio z paska sterowania, brak architektury wtyczek (**Lua/JS**), brak **Chromecast / DLNA**, brak osobnego pliku `NOTICE`, brak pipeline'ów CI dla **Windows (MSVC + NSIS)** i **macOS (DMG)** (CI obsługuje tylko Linux).

---

## 4. Błędy, zapachy kodu, luki obsługi błędów i braki w testach

- **Obsługa błędów w silniku (`MpvPlayerEngine.cpp`)**:
  - `MPV_EVENT_LOG_MESSAGE` przekazuje wszystkie komunikaty `<= MPV_LOG_LEVEL_ERROR` bezpośrednio jako `errorOccurred`, co może powodować serię toastów przy uszkodzonych ramkach strumienia, nawet gdy odtwarzanie trwa dalej.
  - `buildEqualizerFilterString` nadpisuje całą właściwość `af` jednym ciągiem, co utrudni bezpieczne łączenie z kompresorem dynamiki, ReplayGain czy `loudnorm`.
  - Opcja `load-unsafe-playlists=yes` jest ustawiona globalnie bez rozróżnienia źródła lokalnego i zdalnego.
- **Zależność od `ffmpeg` CLI**: `FramePreviewer` i `AudioSpectrumExtractor` po cichu nie działają, jeśli w `PATH` brak binarki `ffmpeg` (brak komunikatu diagnostycznego ani bundlowania/opcjonalnego fallbacku). `AudioSpectrumExtractor` buforuje w pamięci do 720 s FFT dla każdego otwieranego pliku wideo i audio.
- **Brak wirtualizacji w UI**: `FormatsDialog` tworzy wprost ponad 500×2 `QTableWidgetItem`, co spowalnia otwarcie dialogu w słabszym sprzęcie.
- **Luki w testach**:
  - Brak testów jednostkowych i integracyjnych warstwy UI (`MainWindow`, `ConvertDialog`, `SettingsDialog`).
  - Brak testów logiki `FramePreviewer`, `MpvPlayerEngine` (poza helperami statycznymi), `AppUpdater` z mockowanym `QNetworkAccessManager` oraz drag-and-drop w `PlaylistModel`.

---

## 5. Ryzyka (licencje, wydajność, bezpieczeństwo)

| Obszar | Ryzyko | Ocena i zalecana mitygacja |
|---|---|---|
| **Licencje** | Dystrybucja binarna łączy Qt 6 (LGPLv3/GPLv3), libmpv i FFmpeg (często kompilowany z `--enable-gpl`, np. x264/x265/libass). Włączenie `--enable-nonfree` naruszyłoby GPL. | MeMiPlayer ma licencję `GPL-3.0-or-later` (`LICENSE`) oraz `THIRD_PARTY_LICENSES.md`. Należy dodać formalny plik `NOTICE`, weryfikować w CI brak flag `--enable-nonfree` oraz pamiętać o informacjach prawnych dla `dvd://`/`bd://` (`libdvdcss`). |
| **Bezpieczeństwo** | `AppUpdater::downloadAssetToStaging` dopuszcza pustą sumę `expectedSha256`, jeśli `digest` i `SHA256SUMS` nie zostaną znalezione; `load-unsafe-playlists=yes` w `mpv` przy zdalnych playlistach. | Wymusić obecność i zgodność `SHA-256` dla self-update AppImage; włączać bezpieczne ładowanie playlist lub walidować ścieżki spoza lokalnego katalogu; sanityzować linki w opisach wydań. |
| **Wydajność** | Częste wywołania procesu `ffmpeg` podczas szybkiego przesuwania kursora nad osią czasu (`FramePreviewer`) oraz dekodowanie do 12 min audio na starcie w `AudioSpectrumExtractor` (nawet przy wideo, gdy wizualizator może nie być używany). | Wprowadzić krótki debounce (np. 60–80 ms) przed uruchomieniem `ffmpeg` w `FramePreviewer` i uruchamiać `AudioSpectrumExtractor` leniwie (tylko dla plików bez wideo lub przy widocznym wizualizatorze). |
