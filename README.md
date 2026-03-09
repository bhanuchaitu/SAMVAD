# SAMVAD — Intelligent Chord & Raga Detection System

> Real-time and file-based music analysis for Western chord detection and Indian raga identification.  
> Built for professionals. Designed for accuracy. Engineered for speed.

---

## What is SAMVAD?

SAMVAD is a dual-brain music analysis engine that simultaneously detects:

| Engine                  | Capability                                                                                                    |
| ----------------------- | ------------------------------------------------------------------------------------------------------------- |
| **Western Brain**       | 200+ chord types, inversions, slash chords, functional harmony (Roman numerals), key detection, voice leading |
| **Indian Brain**        | 30 built-in ragas (20 Hindustani + 10 Carnatic), 22-shruti mapping, pakad phrase matching, all 6 gamaka types |
| **Analysis Engine**     | MIDI + audio file parsing, tempo map, structural segmentation (Intro/A/B/Outro), global key detection         |
| **Confidence Scorer**   | Multi-factor scoring (beat alignment × harmonic fit × consensus) with green/amber/red color coding            |
| **Exact Note Pipeline** | ONNX-backed polyphonic transcription → harmonic bed extraction → microtonal overlay → MIDI/JSON export        |
| **Jam Station UI**      | Full-screen 60 fps live HUD: chord + raga, confidence meters, forbidden-note warnings, piano keys             |
| **Timeline View UI**    | DAW-style 3-lane view: structural lane, chord/raga lane, piano roll with pitch contour + gamaka markers       |

Built for **< 5 ms live latency** with a lock-free five-thread C++20 architecture.

---

## Architecture

```
┌──────────────────────────────────────────────────────────────┐
│                        Input Sources                         │
│  Live MIDI ──────────────────────────────────────────┐       │
│  MIDI File  (.mid) → MidiFileAnalyzer                │       │
│  Audio File (.wav/.mp3/.flac) → AudioFileAnalyzer    │       │
│  Audio File (.wav/.mp3/.flac) → ExactNotePipeline ───┤       │
└──────────────────────────────────────────────────────┘       │
                          │                                     │
         ┌────────────────┴───────────────────────┐            │
         │         Lock-Free Queue (live)          │            │
         └────────────┬──────────┬────────────────┘            │
         ▼            ▼          ▼                              │
  ┌────────────┐ ┌──────────┐ ┌──────────┐                     │
  │ Western    │ │ Indian   │ │ Temporal │                     │
  │ Brain      │ │ Brain    │ │ Buffer   │                     │
  │ ChordDetect│ │ SwaraMap │ │ 200ms    │                     │
  │ KeyDetect  │ │ NGram    │ │ Consensus│                     │
  │ VoiceLeadin│ │ Gamaka   │ │ vote     │                     │
  └─────┬──────┘ └────┬─────┘ └────┬─────┘                    │
        └─────────────┴────────────┘                           │
                       │                                        │
           ┌───────────▼───────────┐                           │
           │   ConfidenceScorer    │◄── beat · duration        │
           │  + StructuralAnalyzer │    consensus · fit         │
           └───────────┬───────────┘                           │
                       ▼                                        │
               Detection Result                                 │
                                                                │
┌──────────────────────────────────────────────────────────────┐
│              Exact Note Pipeline (Phase 4)                   │
│                                                              │
│  Audio (.wav/.mp3/.flac)                                     │
│       ↓                                                      │
│  AudioTranscriber ─── ONNX Basic Pitch (or fallback ACF) ──→ │
│       ↓  TranscriptionResult (notes + pitch contour)         │
│  HarmonicBedExtractor → ChordDetector → HarmonicBedResult    │
│       ↓  (sliding-window chord slices)                       │
│  MicrotonalAnalyzer → RagaDetector + GamakaDetector          │
│       ↓  (swara/shruti + gamaka annotation)                  │
│  FullAnalysisData ────→ MidiExporter (.mid)                  │
│                  └────→ AnalysisJsonExporter (.json)         │
│                  └────→ TimelineView (DAW UI)                │
└──────────────────────────────────────────────────────────────┘
```

### Five-Thread Model

| Thread           | Priority            | Responsibility                               |
| ---------------- | ------------------- | -------------------------------------------- |
| Audio/MIDI Input | Real-time (highest) | Read events, push to lock-free queue, ≤ 5 ms |
| Western Brain    | High                | Chord + key + voice leading, every 10 ms     |
| Indian Brain     | High                | Raga + gamaka detection, every 10 ms         |
| UI Rendering     | Medium              | 60 fps display updates, confidence meters    |
| File Processing  | Background          | Batch MIDI/audio analysis, pausable          |

---

## Tech Stack

| Component             | Technology    | Version                             |
| --------------------- | ------------- | ----------------------------------- |
| Language              | C++20         | GCC 11+ / Clang 14+ / MSVC 2019+    |
| Audio Framework       | JUCE          | 8.x (FetchContent)                  |
| Python Bridge         | pybind11      | 2.13.6                              |
| JSON Raga Loading     | nlohmann/json | 3.11.3                              |
| Testing               | Catch2        | 3.7.1                               |
| Build System          | CMake         | 3.22+                               |
| ML Inference (opt-in) | ONNX Runtime  | 1.x (via `-DSAMVAD_ENABLE_ONNX=ON`) |

---

## Project Structure

```
SAMVAD/
├── CMakeLists.txt
├── raga-database/                ← Git submodule (community-editable JSON)
│   └── ragas/carnatic.json
├── include/samvad/
│   ├── common/MusicTypes.h       ← Core types (Chord, Swara, RagaCandidate…)
│   ├── core/
│   │   ├── Engine.h              ← 5-thread orchestrator
│   │   ├── LockFreeQueue.h       ← SPSC ring buffer
│   │   ├── TemporalBuffer.h      ← Anti-flicker 200ms window
│   │   ├── UIMessageQueue.h      ← Lock-free inter-thread messages
│   │   ├── UIRenderer.h          ← UIDisplayState + Thread 4 skeleton
│   │   └── HandSeparator.h       ← Adaptive left/right hand split
│   ├── western/
│   │   ├── ChordDetector.h       ← 200+ chord template matching
│   │   ├── FunctionalHarmony.h   ← Roman numeral analysis
│   │   ├── KeyDetector.h         ← Krumhansl-Schmuckler
│   │   └── VoiceLeading.h        ← Parallel 5th/8th detection
│   ├── indian/
│   │   ├── RagaDatabase.h        ← 30 ragas, JSON loading, dual index
│   │   ├── SwaraMapper.h         ← 22-shruti context-aware mapping
│   │   ├── NGramAnalyzer.h       ← Weighted pakad phrase scoring
│   │   ├── GamakaDetector.h      ← 6 gamaka types + pitch bend events
│   │   └── RagaDetector.h        ← Indian Brain orchestrator
│   ├── analysis/                 ← Phase 3 File Analysis Engine
│   │   ├── MidiFileAnalyzer.h    ← End-to-end .mid pipeline
│   │   ├── AudioFileAnalyzer.h   ← WAV/FLAC/MP3 onset detection
│   │   ├── TempoAnalyzer.h       ← BPM stats + beat grid + style
│   │   ├── StructuralAnalyzer.h  ← Novelty-based section detection
│   │   └── ConfidenceScorer.h    ← Multi-factor composite score
│   ├── transcription/            ← Phase 4 Exact Note Pipeline
│   │   ├── AudioTranscriber.h    ← ONNX/fallback polyphonic transcription
│   │   ├── HarmonicBedExtractor.h← Sliding-window chord extraction from notes
│   │   ├── MicrotonalAnalyzer.h  ← Swara/gamaka annotation on transcribed notes
│   │   ├── MidiExporter.h        ← JUCE MIDI file writer (pitch bend support)
│   │   ├── AnalysisJsonExporter.h← Full analysis JSON (western + indian brain)
│   │   └── ExactNotePipeline.h   ← End-to-end pipeline coordinator
│   └── ui/
│       ├── JamStationComponent.h ← Live performance HUD (60 fps, Mode 1)
│       ├── ChordDisplay.h
│       ├── RagaDisplay.h
│       ├── ConfidenceMeter.h
│       ├── ForbiddenNoteWarning.h
│       ├── PianoKeysDisplay.h
│       └── TimelineView.h        ← DAW-style 3-lane analysis timeline (Phase 4)
├── src/                          ← Implementations mirroring include/
│   ├── transcription/            ← Phase 4 pipeline implementations
│   │   ├── AudioTranscriber.cpp
│   │   ├── HarmonicBedExtractor.cpp
│   │   ├── MicrotonalAnalyzer.cpp
│   │   ├── MidiExporter.cpp
│   │   ├── AnalysisJsonExporter.cpp
│   │   └── ExactNotePipeline.cpp
│   └── ui/
│       └── TimelineView.cpp
├── tests/
│   ├── core/                     ← Phase 1 + 2 tests
│   ├── western/
│   ├── indian/
│   └── analysis/                 ← Phase 3 tests
└── .github/workflows/            ← CI/CD (Windows + macOS + Linux)
```

---

## Build Instructions

### Prerequisites

- CMake 3.22+ (required by JUCE 8.x)
- C++20 compiler: MSVC 2022+ / GCC 11+ / Clang 14+
- Git (FetchContent fetches JUCE, pybind11, Catch2, nlohmann/json automatically)
- Python 3.8+ (optional — pybind11 bridge)

### Build

```bash
# Clone with submodules
git clone --recurse-submodules https://github.com/your-username/SAMVAD.git
cd SAMVAD

# Configure + build
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release -j$(nproc)

# Run all tests
cd build && ctest --output-on-failure

# Run CLI
./build/bin/samvad_cli
```

### Windows (MSVC)

```powershell
# VS 2022
cmake -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
.\build\bin\Release\samvad_cli.exe

# VS 2019 Build Tools (current dev environment)
cmake -B build -G "Visual Studio 16 2019" -A x64
cmake --build build --config Release
.\build\bin\Release\samvad_cli.exe
```

### Enable ONNX Runtime (ML Transcription)

```powershell
# Download ONNX Runtime from https://github.com/microsoft/onnxruntime/releases
# then pass its path at configure time:
cmake -B build -G "Visual Studio 16 2019" -A x64 `
  -DSAMVAD_ENABLE_ONNX=ON `
  -DONNX_RUNTIME_DIR="C:/onnxruntime"
cmake --build build --config Release
```

### Build Options

| Option                   | Default    | Description                                     |
| ------------------------ | ---------- | ----------------------------------------------- |
| `SAMVAD_ENABLE_PYTHON`   | ON         | Embedded Python via pybind11                    |
| `SAMVAD_ENABLE_JSON`     | ON         | nlohmann/json raga loading + JSON export        |
| `SAMVAD_USE_SYSTEM_JUCE` | OFF        | Use system JUCE instead of FetchContent         |
| `SAMVAD_ENABLE_ASAN`     | ON (Debug) | AddressSanitizer                                |
| `SAMVAD_ENABLE_UBSAN`    | ON (Debug) | UndefinedBehaviorSanitizer                      |
| `SAMVAD_ENABLE_TSAN`     | OFF        | ThreadSanitizer                                 |
| `SAMVAD_ENABLE_ONNX`     | OFF        | ONNX Runtime ML transcription backend           |
| `ONNX_RUNTIME_DIR`       | —          | Path to extracted ONNX Runtime SDK (req. above) |

---

## Key Algorithms

### Western

- **Chord Detection**: PCS template matching (200+ types). Root disambiguation via bass-note weighting. Slash chord support.
- **Key Detection**: Krumhansl-Schmuckler Pearson correlation against all 24 major/minor profiles. Profile weight for pitch class `pc` in key `root` is `profile[(pc - root + 12) % 12]` (correct direction — earlier `(pc + root)` sign error caused all non-C keys to mis-detect). Modulation tracking via sliding window.
- **Voice Leading**: 4-voice analysis — parallel 5ths/8ths, anti-parallel, contrary motion bonus. `Excellent` → `Good` → `Fair` → `Poor` quality enum.
- **Functional Harmony**: Roman numeral analysis (I–VII, i–vii), common progression detection (ii-V-I, I-IV-V, circle).

### Indian

- **22-Shruti Mapping**: Context-aware PC → shruti based on active raga's aroha/avaroha. Pitch-bend refines to exact cents using `kShrutiCents[22]`.
- **Phrase Scoring**: Weighted n-gram composite = aroha/avaroha ratio + pakad importance bonus + vadi/samvadi bonus − varjya penalty.
- **Gamaka Detection**: Kampita (oscillation ≥1.5 Hz), Andolan (<1 Hz, >500 ms), Meend (monotonic glide), Jaru (directional slide), Nokku (velocity ≥50 per sensitivity — detected on single note, no look-ahead required), Kan (grace note <80 ms). Pitch-bend events drive Kampita/Andolan/Meend/Jaru; note events drive Nokku/Kan/Jaru. Base reference note must be fed **before** pitch-bend events.
- **Anti-Flicker Consensus**: `TemporalBuffer` scores by voting count → max confidence → most-recent timestamp. Tiebreaks on recency ensure the latest chord wins when vote counts are equal. `retroCorrect()` replaces the stable chord with the late-arriving correction and reports the resulting chord via `getRetroCorrectedChord()`.
- **Top-3 Candidates**: Always returns ranked candidates with confidence + forbidden-note flags.

### Phase 3 Analysis

- **MidiFileAnalyzer**: JUCE `juce::MidiFile`. Extracts tempo events, beat grid, all notes → timed chord + raga timelines + global key.
- **AudioFileAnalyzer**: JUCE `AudioFormatManager`. Energy-threshold onset detection + autocorrelation pitch. BPM via IOI histogram.
- **TempoAnalyzer**: Median/min/max BPM, CV variance, style (Stable / Rubato / Accelerando / Ritardando / Mixed).
- **StructuralAnalyzer**: Chroma novelty function → local peaks → section boundaries. Labels: Intro / A / A' / B / Bridge / Outro. Form string: `"Intro A B A Outro"`.
- **ConfidenceScorer**: `composite = pow(raw, 3) × pow(beatAlign, 1.5) × pow(harmonicFit, 1.5) × consensus × pow(duration, 0.5) × pow(velocity, 0.5)` normalized to 8th root. Colors: `#4CAF50` / `#FF9800` / `#F44336`.

### Phase 4 Exact Note Pipeline

- **AudioTranscriber**: ONNX Runtime backend loads `basic_pitch.onnx` (Spotify Basic Pitch C++ port). Outputs `TranscribedNote` list with per-note `pitchBendCents` from pitch contour. Fallback: autocorrelation pitch + energy onset when ONNX is off.
- **HarmonicBedExtractor**: Sliding window (0.5 s, 0.25 s hop) over transcribed notes → PCS → `ChordDetector` → `HarmonicSlice` with confidence-weighted chord candidates. Downstream histogram-based key estimation.
- **MicrotonalAnalyzer**: Converts `TranscribedNote` + pitch contour into `NoteEvent`/`PitchBendEvent` streams → feeds `RagaDetector` + `GamakaDetector`. Annotates each note with swara name, shruti, gamaka type, and cents from Sa.
- **MidiExporter**: Uses `juce::MidiMessageSequence`. Writes tempo track, note track with pitch-bend CC, optional chord track (text events). `secondsToTicks()` uses BPM from tempo map.
- **AnalysisJsonExporter**: `nlohmann::json` output with `western_brain.chord` + `indian_brain.raga` / `gamaka` / `pitch_bend_cents` structure. Falls back to error string without `SAMVAD_HAS_JSON`.
- **ExactNotePipeline**: Coordinates all 5 stages with progress callback (0 → 1.0). Reports per-stage timing via `std::chrono`. Assembles `FullAnalysisData` for direct use by `TimelineView`.
- **TimelineView**: 3-lane JUCE `Component` — structural lane (coloured segments), chord+raga lane (split top/bottom), piano roll (note blocks + contour path + gamaka diamond markers). Mouse drag = playhead, wheel = scroll/zoom.

---

## Performance Targets

| Metric                              | Target            | Status                |
| ----------------------------------- | ----------------- | --------------------- |
| Live detection latency              | < 5 ms            | ✅ Phase 1            |
| Anti-flicker on rapid chords        | 100% zero-flicker | ✅ Phase 1            |
| Test suite                          | 120/120 passing   | ✅ 100% green         |
| Western chord accuracy              | 97%+              | 🔄 Validation pending |
| Raga phrase detection (20-raga set) | 85%+              | 🔄 Validation pending |
| Hand separation accuracy            | 90%+              | 🔄 Validation pending |
| MIDI file analysis (3 min)          | < 3 s             | 🔄 Benchmark pending  |
| Audio file analysis (3 min)         | < 45 s            | 🔄 Benchmark pending  |
| ONNX transcription (3 min audio)    | < 30 s            | 🔄 Benchmark pending  |

---

## Security

- `-fstack-protector-strong` (GCC/Clang), `/GS` (MSVC)
- FORTIFY_SOURCE level 2
- Position-independent executables (PIE/ASLR)
- Control Flow Guard (`/guard:cf` MSVC)
- ASan + UBSan in Debug builds
- Memory-mapped file I/O for large MIDI files
- Object pools + lock-free queues — zero allocation on audio hot path

---

## Phase Roadmap

| Phase       | Scope                                                                                                                                                        | Status         |
| ----------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------ | -------------- |
| **Phase 1** | Core engine, 200+ chord detection, 5-thread architecture, temporal anti-flicker, CLI                                                                         | ✅ Complete    |
| **Phase 2** | 30-raga Indian brain (22-shruti, 6 gamakas, pakad scoring), KeyDetector, VoiceLeading, HandSeparator                                                         | ✅ Complete    |
| **Phase 3** | MidiFileAnalyzer, AudioFileAnalyzer, TempoAnalyzer, StructuralAnalyzer, ConfidenceScorer, Jam Station UI (60 fps HUD), Timeline View (DAW-style)             | ✅ Complete    |
| **Phase 4** | Exact Note Pipeline (ONNX transcription + harmonic bed + microtonal overlay + MIDI/JSON export); Demucs v4 stem sep, CREPE pitch tracking, SymphonyNet orch. | 🔄 In Progress |
| **Phase 5** | PDF/MusicXML/MIDI export, 100+ raga DB, user calibration, gamaka fingerprinting, practice analytics, VST3/AU plugin                                          | ⏳ Planned     |

---

## Future Scope

### Phase 4 Remaining (In Progress)

- **Demucs v4 stem separation**: Pre-process mixed audio to isolate melody / harmony / bass / drums before `AudioTranscriber`. Integrated upstream in `ExactNotePipeline`.
- **CREPE pitch tracking**: Replace autocorrelation fallback in `AudioTranscriber` with CREPE ONNX model for < 10 cent monophonic accuracy. Feeds richer `pitchBendCents` into `MicrotonalAnalyzer`.
- **SymphonyNet orchestration**: Orchestral MIDI generator — auto-voice-route transcribed notes to SATB/orchestral staves, humanization pass (CC1/CC11 automation, micro-timing jitter).
- **Tests for transcription pipeline**: Add `tests/transcription/` covering `AudioTranscriber`, `HarmonicBedExtractor`, `MicrotonalAnalyzer`, `ExactNotePipeline` end-to-end round-trip.

### Phase 5 — Distribution

- **VST3 / AU plugin**: Run SAMVAD inside Ableton, Logic, FL Studio, Reaper.
- **Export suite**: PDF chord sheets (`libharu`), MusicXML (`tinyxml2`), annotated MIDI, CSV.
- **Raga database expansion**: Community-contributed to 100+ ragas via Git submodule PRs.
- **User calibration wizard**: Instrument, split point, Sa frequency, display preferences.
- **Gamaka style fingerprinting**: Adaptive ML tracking individual ornamental patterns.
- **Practice analytics**: Session history, accuracy trends, progress dashboard.

---

## License

MIT License — See [LICENSE](LICENSE) for details.
