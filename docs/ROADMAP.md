# Roadmapa rozwoju MeMiPlayer (`docs/ROADMAP.md`)

Plan oparto na audycie z [docs/AUDIT.md](AUDIT.md). Prace w **Fazie 2** realizowane będą małymi krokami na osobnych gałęziach `feature/*` odchodzących od `dev` (1 commit = 1 funkcja w konwencji Conventional Commits, bez pushowania bezpośrednio na `main`).

Legenda oszacowań: **S** (małe, do kilku godzin), **M** (średnie, ~1–2 dni), **L** (duże, wielomodułowe).

---

## Priorytet P0 — Stabilizacja, CI, bezpieczeństwo i kluczowe braki UX

| ID | Zadanie | Oszacowanie | Gałąź docelowa | Opis i kryterium ukończenia |
|---|---|---|---|---|
| **P0-1** | Naprawa `test_settings_resume` w CTest i odblokowanie `dev-build` | **S** | `feature/fix-ctest-changelog-path` | Podpięcie `:/changelog.json` do `memiplayer_core` (lub przekazanie `MEMIPLAYER_SOURCE_DIR` w `CMakeLists.txt`), aby `ctest --test-dir build` przechodził w 100% na CI i publikował działający `dev-build` dla `install.sh --dev`. |
| **P0-2** | Twarda weryfikacja `SHA-256` w `AppUpdater` + bezpieczeństwo `mpv` | **S** | `feature/updater-hardening` | Odrzucenie self-update bez ważnego hasha `SHA-256`; ograniczenie `load-unsafe-playlists` i filtrowanie nadmiarowych błędów z `MPV_EVENT_LOG_MESSAGE`. |
| **P0-3** | Domyślny język angielski + nagłówek z logo, wersją/DEV i wyborem 2 ikon | **M** | `feature/branding-icons-default-en` | Ustawienie domyślnego języka `English`, dodanie wariantu 2 ikon (`Line-Art` i `Neon Glow` z dostarczonej grafiki) w ustawieniach + nagłówek aplikacji z nazwą, wersją i oznaczeniem `DEV` wzorowany na Auralune. |
| **P0-4** | Optymalizacja CPU/RAM (`FramePreviewer` debounce + leniwy `AudioSpectrumExtractor`) | **S** | `feature/perf-preview-spectrum` | Debounce 60–80 ms dla żądań podglądu klatek oraz dekodowanie spektrum tylko dla audio / aktywnego wizualizatora; porządek z pustymi katalogami i `NOTICE`. |
| **P0-5** | Prawdziwe odtwarzanie **gapless** (`gapless-audio`) | **M** | `feature/gapless-playback` | Konfiguracja `gapless-audio=yes` i kolejkowania następnego utworu przez `loadfile ... append-play` przy zachowaniu poprawnej synchronizacji `PlaylistManager` i `ResumeHistoryStore`. |

---

## Priorytet P1 — Pełna specyfikacja odtwarzacza, audio/wideo, UX i multi-platform CI

| ID | Zadanie | Oszacowanie | Gałąź docelowa | Opis i kryterium ukończenia |
|---|---|---|---|---|
| **P1-1** | Rozbudowa Audio DSP: kompresor dynamiki, ReplayGain i `loudnorm` | **M** | `feature/audio-dsp-compressor-replaygain` | Modularyzacja łańcucha filtrów `af` (nazwane filtry `@eq`, `@comp`, `@norm`), dodanie suwaka kompresora (`acompressor`) oraz wyboru trybu normalizacji (`ReplayGain` / EBU R128 `loudnorm` / `dynaudnorm`). |
| **P1-2** | Rozbudowa Wideo DSP: HDR → SDR tone mapping, obrót i skalowanie/zoom | **M** | `feature/video-hdr-rotate-zoom` | Konfiguracja `tone-mapping` (`bt.2390`/`hable`/`reinhard`) i `target-trc`, kontrolki obrotu (`0°/90°/180°/270°` — `video-rotate`) i zoomu (`video-zoom`) w `VideoEffectsDialog` i menu. |
| **P1-3** | Przeciąganie wierszy w playliście (drag & drop `InternalMove`) | **S** | `feature/playlist-drag-reorder` | Implementacja `flags()`, `supportedDropActions()`, `mimeData()`/`dropMimeData()` w `PlaylistModel` oraz włączenie przeciągania w `PlaylistPanel` z zachowaniem `m_currentIndex`. |
| **P1-4** | Integracja systemowa: klawisze multimedialne + MPRIS / SMTC / Now Playing | **L** | `feature/media-keys-mpris-smtc` | Warstwa abstrakcji `IMediaSessionBridge`: DBus MPRIS2 na Linuksie, Windows SMTC (`SystemMediaTransportControls`), macOS `MPNowPlayingInfoCenter` + globalne/systemowe skróty multimedialne. |
| **P1-5** | Picture-in-Picture + gesty myszy/touchpada + tryb A-B / nagrywanie fragmentu | **M** | `feature/pip-gestures-ab-clip` | Osobny tryb PiP (ramka bez obramowania w rogu ekranu), obsługa przewijania/głośności gestami touchpada i rolką myszy, znaczniki pętli A-B oraz eksport klipu A-B / szybkie nagrywanie bieżącego źródła. |
| **P1-6** | Zewnętrzne pliki tłumaczeń (`i18n` JSON/Qt Linguist) | **M** | `feature/i18n-external-files` | Przeniesienie słowników PL/EN z kodu C++ (`I18nManager.cpp`) do zewnętrznych plików zasobów tłumaczeń z automatycznym testem kompletności kluczy. |
| **P1-7** | CI/CD dla **Windows (MSVC + NSIS)** i **macOS (DMG)** + plik `NOTICE` | **L** | `feature/multiplatform-ci-packaging` | Dodanie jobów GitHub Actions dla `windows-latest` (`windeployqt` + NSIS `.exe`/`.msi`) oraz `macos-latest` (`macdeployqt` + `.dmg`), komplet skryptów w `packaging/windows/` i `packaging/macos/`, dodanie `NOTICE` i testów weryfikujących brak `--enable-nonfree`. |

---

## Priorytet P2 — Funkcje zaawansowane i rozszerzalność

| ID | Zadanie | Oszacowanie | Gałąź docelowa | Opis i kryterium ukończenia |
|---|---|---|---|---|
| **P2-1** | Biblioteka mediów z miniaturami i metadanymi (ID3 / okładki) | **L** | `feature/media-library-tags` | Lokalne indeksowanie folderów (SQLite + TagLib / FFmpeg metadata), ekstrakcja okładek albumów, miniatury wideo oraz widok katalogowy w panelu bocznym. |
| **P2-2** | Automatyczne pobieranie napisów (OpenSubtitles API) | **M** | `feature/opensubtitles-search` | Opcjonalny klient REST OpenSubtitles z kluczem API przechowywanym w ustawieniach, wyszukiwaniem po hashu pliku/nazwie i pobieraniem `.srt` do pamięci/dysku. |
| **P2-3** | System rozszerzeń / wtyczek (Lua lub JS przez QJSEngine) | **L** | `feature/plugins-qjs-lua` | Lekkie API skryptowe dla zdarzeń odtwarzania, własnych źródeł i filtrów (piaskownica w `QJSEngine` bez dostępu do systemu bez zgody). |
| **P2-4** | Streaming sieciowy wyjściowy (Chromecast / DLNA) | **L** | `feature/cast-chromecast-dlna` | Wykrywanie urządzeń w sieci lokalnej (mDNS/SSDP) i przekazywanie strumienia/transkodowania przez FFmpeg HTTP server. |

---

## Proponowana kolejność prac po akceptacji

1. **Etap 1 (naprawy krytyczne P0-1..P0-4)**: naprawa testu `data/changelog.json` na CI, wzmocnienie `AppUpdater`, ustawienie domyślnego języka `en` + nagłówka wersji/DEV i przełącznika 2 ikon, debounce podglądu i leniwe FFT.
2. **Etap 2 (rdzeń odtwarzania P0-5, P1-1, P1-2, P1-3)**: gapless playback, kompresor + ReplayGain/`loudnorm`, HDR tone-mapping + obrót/zoom, drag-and-drop w playliście.
3. **Etap 3 (system, eksport i pakowanie P1-4..P1-7)**: MPRIS/SMTC/Now Playing, PiP + gesty + A-B clip, pliki tłumaczeń, pełne CI/instalatory Windows + macOS + Flatpak.
4. **Etap 4 (rozbudowa P2-1..P2-4)**: biblioteka mediów, OpenSubtitles, system wtyczek i Chromecast/DLNA.
