# NACHTVOX

**NACHTVOX** ist ein Dreamcore-Wizard-Vocal-Chain-Plugin (VST3 / AU / Standalone) auf Basis von **C++ / JUCE 8**. Es bündelt die komplette Effektkette für atmosphärische, druckvolle und schwebende Vocals in einem kompakten Interface – von sauberem Aufräumen bis zu satter Sättigung, Kompression, Air, Doubling und Hall/Space.

---

## Parameter

| Parameter | Funktion |
| --- | --- |
| **Clean** | Räumt den Low-End- und Mulm-Bereich der Vocal-Aufnahme auf |
| **Drive** | Fügt Sättigung, Wärme und harmonische Obertöne hinzu |
| **Smash** | Kompression für Präsenz, Durchsetzungskraft und konstante Lautstärke |
| **Air** | Hebt seidige Höhen und Luftigkeit im Top-End an |
| **Double** | Verbreitert die Stimme durch dezentes bis deutliches Vocal-Doubling |
| **Space** | Dreamcore-Raumanteil für Tiefe, Fahne und Atmosphäre |
| **Mix** | Stufenloses Wet/Dry-Verhältnis für Parallel-Processing |
| **Output** | Ausgangspegel zur sauberen Lautstärkeanpassung |
| **Bypass** | Schaltet die Effektkette zum A/B-Vergleich auf Durchgang |

## Presets

| Preset | Charakter |
| --- | --- |
| **Clean Smoke** | Klar, kontrolliert und leicht angewärmt für rohe Lead-Vocals |
| **Purple Hook** | Breit, glänzend und durchsetzungsstark für Hooks und Refrains |
| **Cloud Adlibs** | Luftig, weit und stark im Space für schwebende Adlibs und Layer |
| **Syrup Dream** | Warm, dicht und verträumt mit satter Textur |
| **Late Night Raw** | Direkt, rau und nahbar für intime Strophen |

---

## Windows `.vst3` bekommen

### Option 1: GitHub Actions Cloud-Build (ohne lokale Installation)

1. Push das Repository auf GitHub (Branch `main` oder `master`).
2. Öffne den Tab **Actions** im Repository.
3. Der Workflow **Build NACHTVOX** startet automatisch (oder manuell über **Run workflow**).
4. Nach Abschluss im Run unter **Artifacts** die Datei **`NACHTVOX-Windows-VST3`** herunterladen und entpacken.
5. Darin liegt der fertige Ordner **`NACHTVOX.vst3`**.

*(Bei macOS steht parallel **`NACHTVOX-macOS-VST3-AU`** mit `.vst3` und `.component` bereit. Bei Git-Tags wie `v1.0.0` oder aktiviertem `create_release` erstellt der Workflow automatisch ein GitHub Release.)*

### Option 2: Lokaler Build auf Windows (`build_windows.bat`)

Voraussetzungen:
- [CMake](https://cmake.org/download/) (`winget install Kitware.CMake`)
- Visual Studio 2022 (Community oder Build Tools) mit der Workload **Desktopentwicklung mit C++**
- Internetverbindung beim ersten Build (für JUCE via CMake FetchContent)

Starte **`build_windows.bat`** per Doppelklick (oder in der Eingabeaufforderung). Das Skript baut `NACHTVOX_VST3` und `NACHTVOX_Standalone` im Release-Modus und gibt am Ende den genauen Pfad aus:

```text
build\NACHTVOX_artefacts\Release\VST3\NACHTVOX.vst3
```

---

## macOS lokal bauen (optional)

Voraussetzungen: Xcode Command Line Tools (`xcode-select --install`) und CMake (`brew install cmake`).

```bash
./build_mac.sh
```

Für ein Universal Binary (Apple Silicon + Intel):

```bash
CMAKE_OSX_ARCHITECTURES="arm64;x86_64" ./build_mac.sh
```

---

## Installation

Kopiere das komplette Bundle (den Ordner, nicht nur einzelne Dateien darin) in den jeweiligen Systemordner:

| Plattform | Format | Zielordner |
| --- | --- | --- |
| **Windows** | VST3 | `C:\Program Files\Common Files\VST3\` |
| **macOS** | VST3 | `~/Library/Audio/Plug-Ins/VST3/` |
| **macOS** | AU | `~/Library/Audio/Plug-Ins/Components/` |

> **Hinweis:** Auf Windows werden für den Ordner `C:\Program Files\Common Files\VST3\` Administratorrechte benötigt.

---

## Plugins in der DAW neu scannen

Nach dem Kopieren einmal den Plugin-Scan in deiner DAW starten:

- **FL Studio:** `Options` → `Manage plugins` → `Find installed plugins`
- **Ableton Live:** `Einstellungen` → `Plug-Ins` → `Erneut scannen` (oder Alt/Option-Klick für vollständigen Rescan)
- **Cubase:** `Studio` → `VST-Plug-In-Manager` → `Alle Plug-In-Informationen aktualisieren`
- **Reaper:** `Options` → `Preferences` → `Plug-ins` → `VST` → `Re-scan`
