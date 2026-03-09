# SAMVAD — Master TODO & Implementation Plan

> **Goal:** Build the world's best-in-class chord & raga detection system — 100% secure, 100% efficient, 100% accurate.  
> **Version:** 1.0 | February 2026  
> **Sources:** SAMVAD_PRD.pdf, SAMVAD_Design_Doc.pdf, SAMVAD_Tech_Stack.pdf

---

## PHASE 1 — FOUNDATION (Months 1–2)

### 1.1 Project Setup & Build System

- [x] Initialize Git repository with `.gitignore` (C++, Python, build artifacts, IDE files)
- [x] Create CMake 3.20+ root `CMakeLists.txt` with `Debug` / `Release` / `RelWithDebInfo` configs
- [x] Integrate JUCE 8.x as a Git submodule or FetchContent dependency
- [x] Integrate pybind11 2.11+ for embedded Python (zero-copy data sharing)
- [x] Set up Git submodule for Raga Database (JSON files)
- [x] Set up Git submodule for Test Suite (labeled audio/MIDI files)
- [x] Adopt GitFlow branching model (`main`, `develop`, `feature/*`, `release/*`, `hotfix/*`)
- [x] Set up GitHub Actions CI/CD pipeline:
  - [x] Auto-build on push to `develop` (Windows MSVC 2022, macOS Xcode 14+, Linux GCC 9+)
  - [x] Run unit + integration tests automatically
  - [x] Measure accuracy on test datasets
  - [x] Generate nightly builds
- [x] Set up code signing infrastructure (DigiCert for Windows, Apple Developer for macOS)
- [x] Create `README.md` with Quick Start Build Instructions
- [ ] Verify build on all 3 platforms (Windows 10+, macOS 11+, Ubuntu 20.04+)

### 1.2 Core C++ Engine Architecture

- [x] Define directory structure: `src/core/`, `src/western/`, `src/indian/`, `src/ui/`, `src/export/`, `tests/`
- [x] Implement Hardware Abstraction Layer:
  - [x] MIDI input via JUCE `AudioDeviceManager` (primary source — 100% accurate pitch data)
  - [x] Audio capture via JUCE (secondary source — gamakas/pitch bends)
  - [ ] File input handler (MIDI, WAV, MP3, FLAC, OGG)
- [x] Implement MIDI input processing with WebMIDI/RtMidi through JUCE
- [x] Set up `ValueTree` for application state management
- [x] Implement object pooling for `Chord` and `Note` objects (zero allocation overhead)
- [x] Set up memory-mapped file support for large MIDI files
- [x] Implement streaming file analysis (10-second chunks, not all-at-once)
- [x] Profile baseline latency — must be consistently **< 5ms**

### 1.3 Multi-Threading Architecture

- [x] **Thread 1 — Audio/MIDI Input (Highest Priority, Real-Time)**
  - [x] Read MIDI events from input device
  - [x] Capture audio samples at 44.1kHz / 48kHz
  - [x] Feed data to temporal buffer
  - [x] Hard constraint: complete within **5ms** per cycle (no dropouts)
- [x] **Thread 2 — Western Brain (High Priority)**
  - [x] Chord detection and analysis
  - [x] Functional harmony computation
  - [x] Update every 10ms
- [x] **Thread 3 — Indian Brain (High Priority)**
  - [x] Phrase pattern matching
  - [x] Raga candidate scoring
  - [x] Update every 10ms
- [x] **Thread 4 — UI Rendering (Medium Priority)**
  - [x] Display updates at 60fps
  - [x] Handle user interactions
  - [x] Animate confidence meters
- [x] **Thread 5 — File Processing (Low Priority, Background)**
  - [x] Batch analysis of uploaded files
  - [x] ML model inference
  - [x] Pausable when system is under load
- [x] Implement inter-thread communication:
  - [x] Lock-free queues between audio thread and processing threads
  - [x] Shared memory with atomic operations for current detection state
  - [x] Message passing for UI updates (no direct shared state — thread safety)

### 1.4 Temporal Stability Engine (Anti-Flicker)

- [x] Implement 200ms sliding harmonic window (configurable)
- [x] Implement 50ms look-ahead to validate harmonic intent
- [x] Implement 10ms update rate (display only stable results)
- [x] Retro-corrective display logic: refine results visually after full context arrives
- [x] Test scenario: C-E-G followed quickly by A → display Am7/C immediately (no flash of "C Major")
- [x] Validate **100% zero-flicker** on rapid chord changes in synthetic tests

### 1.5 Western Brain — Basic Chord Detection

- [x] Implement Pitch Class Set Detection: convert MIDI notes to pitch classes (0–11)
- [x] Implement Chord Template Matching against 200+ chord templates
- [x] Build chord template database: triads, 7ths, basic extensions
- [x] Implement Root Detection (identify bass note vs chord root)
- [x] Implement Inversion Analysis (root position, 1st, 2nd, 3rd inversion)
- [x] Implement `Chord` data structure:
  ```
  root, quality, extensions[], alterations[], inversion, bass_note,
  confidence, timestamp, duration, functional_role
  ```
- [x] Validate: **95%+ accuracy** on 50 test progressions
- [x] Validate: consistent **< 5ms** latency
- [x] Validate: zero flicker on rapid chord changes

### 1.6 Console Test Application

- [x] Build CLI application for algorithm testing (no UI yet)
- [x] MIDI input → real-time chord detection → console output
- [x] Latency profiler integration (log every detection cycle time)
- [x] Write initial unit tests with Catch2:
  - [x] Test triads (major, minor, diminished, augmented)
  - [x] Test 7th chords (dom7, maj7, min7, dim7, half-dim7)
  - [x] Test basic extensions (9th, add9)
  - [x] Test anti-flicker with synthetic input sequences

---

## PHASE 2 — INDIAN INTEGRATION + WESTERN COMPLETENESS (Months 3–4)

### 2.1 Raga Database Construction

- [x] Design JSON schema per raga (see Design Doc):
  - `raga_id`, `tradition` (hindustani/carnatic), `melakarta_id`
  - `arohana`, `avarohana`, `varjya_swaras`
  - `pakad_phrases[]` (phrase, importance, frequency)
  - `gamaka_patterns[]` (swara, type, pitch_deviation_cents, speed)
  - `metadata` (vadi, samvadi, time, rasa)
- [x] Create initial 20 ragas: **10 Carnatic + 10 Hindustani**
- [x] Schema validation: JSON Schema or custom validator to prevent malformed entries
- [x] Load JSON into RagaDatabase at startup for fast querying (custom dual-index map; SQLite deferred to Phase 3)
- [ ] Estimated size: ~50KB/raga × 100 ragas = ~5MB total
- [x] Make raga database a community-contributable Git submodule

### 2.2 Indian Brain — Phrase-Based Raga Detection

- [x] **Swara Mapping System (12-to-22 Shruti)**
  - [x] User sets Sa (tonic) — mandatory for raga detection
  - [x] Map 12-TET keyboard notes to 22 shruti system based on context
  - [x] Context-aware mapping (e.g., Eb → Sadharana Gandharam or Komal Ga depending on phrase)
  - [x] Pitch wheel integration: calculate exact microtonal intervals (cents); `kShrutiCents[22]` array
- [x] **N-Gram Sequence Analysis**
  - [x] Step 1 — N-Gram Extraction:
    - [x] Extract bigrams (S-r, r-G, G-m, m-P, etc.)
    - [x] Extract trigrams (S-r-G, r-G-m, G-m-P, etc.)
    - [x] Track directional patterns: ascending (aroha) vs descending (avaroha)
  - [x] Step 2 — Frequency Analysis:
    - [x] Count occurrence of each n-gram
    - [x] Weight by duration (longer-held sequences are more important)
    - [x] Separate ascending vs descending analysis
  - [x] Step 3 — Pattern Matching:
    - [x] Compare n-gram frequencies against raga database
    - [x] Match pakad phrases (characteristic phrases unique to each raga)
    - [x] Check aroha/avaroha patterns match raga definition
    - [x] Verify no varjya swaras (forbidden notes) present
  - [x] Step 4 — Scoring:
    - [x] Calculate similarity score per raga candidate (0–100%)
    - [x] Penalty for forbidden notes
    - [x] Bonus for exact pakad phrase detection
    - [x] Return **top 3 candidates** with confidence scores
- [x] **Varjya Swara Detection**: flag forbidden notes in real-time (`detectForbiddenSwaras()`)
- [x] **Aroha/Avaroha Detection**: identify ascending vs descending patterns (`isCurrentlyAroha/Avaroha()`)

### 2.3 Gamaka Detection

- [x] Classify gamaka types from pitch wheel / pitch bend data:
  - [x] Kampita (oscillation) — zero-crossing count, rate > 1.5 Hz
  - [x] Nokku (stressed touch) — velocity ≥ 100 × sensitivity
  - [x] Jaru (slide) — 4 consecutive notes in same direction
  - [x] Meend (glide) — monotonic pitch bend ≥ glide threshold cents
  - [x] Kan (grace note) — previous note duration < 80ms
  - [x] Andolan (slow oscillation) — rate < 1.0 Hz, duration > 500ms
- [x] Store gamaka_patterns per raga in database (`GamakaPattern` struct in RagaDefinition)
- [ ] Gamaka style fingerprinting (learn user's ornamental style) — Phase 3

### 2.4 Smart Hand Separation Algorithm

- [x] Dynamically split keyboard input based on pitch range + playing patterns (`HandSeparator`)
- [x] Default: notes below Middle C → Western Chord Engine (harmony)
- [x] Default: notes above Middle C → Indian Raga Engine (melody)
- [x] Adaptive split point based on detected playing style (`gapSplitPoint()` using largest interval gap)
- [ ] Validate: **90%+ hand separation accuracy** — pending integration tests

### 2.5 Complete Western Chord Library

- [x] Expand chord templates to cover ALL types:
  - [x] Triads: major, minor, dim, aug, sus2, sus4
  - [x] 7ths: dom7, maj7, min7, dim7, half-dim7, minMaj7, aug7, augMaj7
  - [x] 9ths: dom9, maj9, min9, add9
  - [x] 11ths: dom11, maj11, min11
  - [x] 13ths: dom13, maj13, min13
  - [x] Alterations: b9, #9, #11, b13
  - [x] Slash chords (C/E, G/B, etc.)
  - [ ] Polychords — Phase 3
- [x] Implement Functional Harmony Analysis:
  - [x] Roman numeral analysis (I, IV, V, ii, vi, etc.) (`FunctionalHarmony`)
  - [x] Common progressions detection (I-IV-V, ii-V-I, circle progressions)
  - [x] Key detection and modulation tracking (`KeyDetector` – Krumhansl-Schmuckler)
- [x] Implement Voice Leading Analysis:
  - [x] Check how chord connects to previous/next chords (`VoiceLeading::analyzeChords()`)
  - [x] Voice leading quality rating with parallel 5th/8th detection

### 2.6 Phase 2 Validation

- [ ] **97%+ Western chord accuracy** on expanded test suite
- [ ] **85%+ raga phrase detection accuracy** on 20-raga set
- [ ] Correctly distinguish **10 pairs of similar ragas** (e.g., Bhairav vs Maya)
- [ ] **90%+ hand separation accuracy**

---

## PHASE 3 — FILE ANALYSIS + UI (Months 5–6)

### 3.1 File Analysis Engine

- [x] **Supported Formats:**
  - [x] MIDI files — multi-track via JUCE `juce::MidiFile` (`MidiFileAnalyzer`)
  - [x] Audio files: WAV, FLAC, OGG, MP3 via JUCE `AudioFormatManager` (`AudioFileAnalyzer`)
- [x] **Global-to-Local Analysis Pipeline:**
  - [x] **Phase A — Pre-Analysis (Big Picture)**
    - [x] Tempo Map Extraction: extract `TempoEvent` list + avg BPM (`TempoAnalyzer`)
    - [x] Key Signature Detection: Krumhansl-Schmuckler global key via `KeyDetector`
    - [x] Structural Analysis: novelty-based segmentation (`StructuralAnalyzer`)
    - [x] Tonic Identification: configurable `setTonic()` on `MidiFileAnalyzer`
  - [x] **Phase B — Beat-Aligned Segmentation**
    - [x] Musical Grid Alignment: `buildUniformGrid()` and `buildGridFromTempoMap()`
    - [x] Smart Boundary Detection: novelty-peak threshold for section boundaries
    - [x] Multi-pass Analysis: chord window (0.5 s) → raga window (2 s) → structural (4 s)
  - [x] **Phase C — Context-Aware Detection**
    - [x] Harmonic Rhythm Analysis: chord timeline windows sized to musical context
    - [x] Voice Leading Awareness: `VoiceLeading::analyzeChords()` from Phase 2
    - [x] Strength Scoring: confidence weighted by beat alignment + duration + consensus
- [ ] **Multi-Algorithm Fusion (Consensus Voting)** — Phase 3.2 (ML) required
  - [x] Chroma-based Detection: PC duration histogram → `KeyDetector`
  - [ ] Deep Learning Model — Phase 3.2
  - [ ] Spectral Pattern Matching — Phase 3.3 (Essentia)
  - [ ] Beat-synchronized Averaging — deferred to integration pass
  - [ ] **Consensus Voting** — deferred pending 3+ detectors
- [ ] **Audio-Specific Processing:**
  - [x] Onset detection: energy-threshold frame analysis in `AudioFileAnalyzer`
  - [x] Basic pitch estimation: autocorrelation in `AudioFileAnalyzer`
  - [ ] Demucs v4 source separation — Phase 4
  - [ ] Tuning calibration — Phase 4
- [ ] **Performance Targets:**
  - [ ] 3-minute MIDI file analyzed in **< 3 seconds** — pending benchmark
  - [ ] 3-minute audio file analyzed in **< 45 seconds** — pending benchmark

### 3.2 ML Models (TensorFlow Lite)

- [ ] **Chord Classification Model**: trained on labeled chord dataset
- [ ] **Raga Phrase Recognition Model**: LSTM-based sequence classifier
- [ ] **Gamaka Classifier**: CNN for pitch contour patterns
- [ ] Use TFLite 2.15+ for on-device inference (low latency, small binary)
- [ ] Bundle pre-trained models with the app — no cloud dependency
- [ ] Implement GPU delegate for TFLite (Phase 4 optimization)

### 3.3 Pitch Tracking (Audio)

- [ ] Integrate CREPE (TensorFlow-based) for monophonic pitch detection (< 10 cents accuracy)
- [ ] Integrate Essentia 2.1+ for:
  - [ ] Beat tracking and tempo detection
  - [ ] Key detection (Krumhansl-Schmuckler algorithm)
  - [ ] Onset detection for note segmentation
  - [ ] Spectral analysis (MFCCs, chroma features)

### 3.4 Confidence Scoring System

- [x] Every detection includes confidence percentage (0.0–1.0)
- [x] Configurable threshold: hide results below X% confidence (`setHighThreshold`, `setMediumThreshold`)
- [x] Scoring factors:
  - [x] Beat alignment (`beatAlignmentScore`)
  - [x] Duration (`durationWeight`)
  - [x] Algorithm consensus (`algorithmConsensus`)
  - [x] Harmonic function fit (`harmonicFitScore`)
  - [x] Velocity proxy (`velocityWeight`)
- [x] Color coding: green (#4CAF50) / amber (#FF9800) / red (#F44336)
- [x] Top 3 candidates returned by `RagaDetector` for uncertain detections
- [x] Visual confidence meter in UI — Phase 3.5

### 3.5 UI — Mode 1: Jam Station (Live Performance)

- [x] JUCE Native UI implementation (`samvad_ui` STATIC library + `samvad_jam` GUI app)
- [x] Large HUD interface, dark mode (#0D0D0D), high-contrast text
- [x] `ChordDisplay` — root + quality (huge font), inversion, functional role badge, stability glow
- [x] `RagaDisplay` — raga name (gold), tradition badge, top-3 candidates, confidence bar
- [x] `ConfidenceMeter` — dual EMA-smoothed bars (Western + Indian), green/amber/red colour coding
- [x] `ForbiddenNoteWarning` — pulsing red overlay when varjya (forbidden) swara is played
- [x] `PianoKeysDisplay` — 25-key C3–C5 keyboard: active notes (blue), chord tones (green), forbidden (red)
- [x] `JamStationComponent` — 60fps `juce::Timer`, DrainQueue() from `UIMessageQueue` each frame
- [x] `JamStationWindow` — `DocumentWindow` wrapper (1200×700, resizable 900×550 – 2560×1600)
- [x] `JamStationApp.cpp` — `JUCEApplication` entry, Engine init, MIDI auto-connect
- [x] MIDI device selector `ComboBox` in top bar
- [x] Latency + FPS display overlay
- [x] **60fps rendering via `startTimerHz(60)` + `repaint()`**
- [ ] OpenGL accelerated rendering (`juce::OpenGLContext`) — Phase 4 polish
- [ ] Gamaka pitch-bend visualisation on piano keys — Phase 4

### 3.6 UI — Mode 2: Forensic Studio (Deep Analysis)

- [ ] DAW-style timeline view with chord + raga layers
- [ ] File upload with drag-and-drop (MIDI + audio)
- [ ] Rules engine feedback + A/B section comparison
- [ ] Loop regions + session recording
- [ ] **60fps rendering, zero lag**

### 3.7 Export — PDF Chord Sheets

- [ ] Integrate `libharu` for PDF generation
- [ ] Render chord names, diagrams, beat markers
- [ ] Multi-page support for long pieces

### 3.8 Phase 3 Validation

- [ ] 3-min MIDI file analyzed in < 3 seconds
- [ ] 3-min audio file analyzed in < 45 seconds
- [ ] UI renders at **60fps with no lag**
- [ ] **95%+ accuracy** on 100 real songs

---

## PHASE 4 — POLISH + DISTRIBUTION (Months 7–8)

### 4.1 UI — Mode 3: Smart Companion (DAW Plugin)

- [ ] Build VST3 plugin using JUCE `AudioProcessor`
- [ ] Build AU (AudioUnit) plugin for macOS
- [ ] Consider AAX for Pro Tools (Phase 5)
- [ ] Embedded DAW interface
- [ ] Auto MIDI marker annotation (write chord markers into DAW timeline)
- [ ] Chord voicing suggestions
- [ ] Raga constraint mode (flag notes outside selected raga)
- [ ] Test: loads without crashes in Ableton, Logic, FL Studio

### 4.2 User Calibration & Learning

- [ ] First-launch calibration wizard:
  - [ ] Select instrument type
  - [ ] Set preferred split point
  - [ ] Set Sa (tonic) for Indian mode
  - [ ] Set display preferences (font size, color scheme, confidence threshold)
- [ ] Personal voicing style learning (ML adapts to user's playing)
- [ ] Gamaka style fingerprinting (learn user's ornamental patterns)
- [ ] Practice analytics and progress tracking
- [ ] Store calibration in encrypted local SQLite (`~/.samvad/user_data.db`)

### 4.3 Full Export Suite

- [ ] **PDF chord sheets** with chord diagrams (libharu)
- [ ] **MusicXML** for Sibelius / Finale / MuseScore (tinyxml2)
- [ ] **MIDI files** with chord marker annotations (midifile library)
- [ ] **CSV / Excel** for data analysis
- [ ] **LilyPond** notation format
- [ ] **Guitar Pro** format
- [ ] Validate: exported MusicXML validated by Sibelius

### 4.4 Expand Raga Database

- [ ] Expand from 20 ragas → **50+ ragas** (eventually 100+ in future phases)
- [ ] Add rare ragas and janya ragas
- [ ] Community contribution workflow (PR-based additions)

### 4.5 Web Application (Electron + React)

- [ ] Electron 31+ desktop wrapper
- [ ] React 18+ UI components
- [ ] Tailwind CSS styling
- [ ] Web Audio API for audio processing
- [ ] WebMIDI API for MIDI input
- [ ] Share code with future web version development

### 4.6 Comprehensive Test Suite

- [ ] **Western Test Suite (1000+ cases):**
  - [ ] Pop/rock progressions (I-V-vi-IV, etc.)
  - [ ] Jazz standards (ii-V-I, altered dominants)
  - [ ] Classical modulations (pivot chords, key changes)
  - [ ] Ground truth: expert musician annotations
- [ ] **Indian Classical Test Suite (500+ recordings):**
  - [ ] Carnatic alapanas in major ragas
  - [ ] Hindustani bandishes with clear pakad phrases
  - [ ] Similar raga pairs (Bhairav vs Maya, etc.)
  - [ ] Ground truth: consensus of 3+ tradition experts
- [ ] Overall target: **97%+ accuracy** across combined suite

### 4.7 Distribution & Packaging

- [ ] **Windows:**
  - [ ] NSIS or Inno Setup `.exe` installer
  - [ ] DigiCert code signing
  - [ ] Bundle Visual C++ Redistributables, embedded Python 3.10+, TFLite DLL
- [ ] **macOS:**
  - [ ] `.dmg` with drag-to-Applications
  - [ ] Apple Developer code signing + notarization
  - [ ] Bundle embedded Python 3.10+ framework, TFLite dylib
- [ ] **Linux:**
  - [ ] `.deb` (Debian/Ubuntu), `.rpm` (Fedora/RHEL), `AppImage` (universal)
  - [ ] Bundle ALSA/JACK dev headers, Python 3.10+, X11/Wayland libs
- [ ] **DAW Plugin:**
  - [ ] VST3 (Windows/macOS/Linux)
  - [ ] AU (macOS only)
  - [ ] Distribute via direct download, Plugin Boutique, Splice

### 4.8 Phase 4 Validation

- [ ] Plugin loads without crashes in Ableton / Logic / FL Studio
- [ ] Exported MusicXML validated by Sibelius
- [ ] **97%+ overall test suite accuracy**
- [ ] **< 200MB RAM**, **< 10% CPU** on modern machines

---

## BEST-IN-CLASS SECURITY — HARDENED TO 100%

### S1. Data Protection & Privacy

- [ ] **Zero cloud dependency**: all detection runs 100% locally, offline
- [ ] User audio/MIDI files: **stored locally ONLY, NEVER uploaded to any server**
- [ ] If cloud sync enabled (Phase 5): **end-to-end encryption BEFORE upload** (AES-256)
- [ ] Practice analytics encrypted at rest using SQLCipher
- [ ] User preferences stored in encrypted local SQLite database
- [ ] **No telemetry / tracking** without explicit opt-in consent
- [ ] Privacy-first architecture: define data flow diagram showing zero server exposure

### S2. Plugin & Binary Security

- [ ] **Sandboxed execution**: DAW plugin runs with minimal OS permissions
- [ ] **Code signing on ALL platforms** (DigiCert Windows, Apple Dev macOS)
- [ ] macOS notarization required for distribution
- [ ] **No network access required** for core functionality (air-gap safe)
- [ ] Verify all binaries with checksums (SHA-256) in release artifacts

### S3. Supply Chain & Dependency Security

- [ ] Pin ALL dependency versions in CMake (no floating versions)
- [ ] Audit all 14 dependency licenses for compatibility (see Dependency Matrix)
- [ ] Run `dependency-check` or equivalent in CI for known CVEs
- [ ] Use Git submodules with pinned commits (not `latest`)
- [ ] Verify third-party library integrity via hash verification
- [ ] JUCE license: use GPLv3 for dev; purchase JUCE Indie license ($40/mo) for commercial release

### S4. Input Validation & Hardening

- [ ] **MIDI input sanitization**: validate all incoming MIDI messages (reject malformed)
- [ ] **Audio file validation**: check headers, prevent buffer overflow from corrupt files
- [ ] **JSON raga database validation**: JSON Schema validation on load (reject malformed ragas)
- [ ] **File path sanitization**: prevent directory traversal in file open dialogs
- [ ] **Integer overflow protection**: use safe integer arithmetic in all audio buffer calculations
- [ ] Fuzz testing on MIDI input parser and audio file parser

### S5. Memory Safety

- [ ] Use RAII throughout C++ codebase (no raw `new`/`delete`)
- [ ] Smart pointers (`std::unique_ptr`, `std::shared_ptr`) for all heap allocations
- [ ] Run Valgrind (Linux) / AddressSanitizer (all platforms) in CI on every build
- [ ] Run ThreadSanitizer to detect data races in multi-threaded code
- [ ] Run UndefinedBehaviorSanitizer in CI
- [ ] Zero use of `unsafe` patterns — all buffer accesses bounds-checked
- [ ] Object pooling prevents fragmentation and use-after-free

### S6. Secure Build & Release Pipeline

- [ ] Enable compiler hardening flags: `-fstack-protector-strong`, `-D_FORTIFY_SOURCE=2`, `-fPIE`
- [ ] Enable ASLR (Address Space Layout Randomization) in all builds
- [ ] Enable DEP/NX (Data Execution Prevention) on Windows
- [ ] Strip debug symbols from release builds
- [ ] Reproducible builds: deterministic output from same source
- [ ] Sign all release artifacts (binaries, installers, plugins)

---

## BEST-IN-CLASS EFFICIENCY & PERFORMANCE — OPTIMIZED TO 100%

### P1. Real-Time Latency (< 5ms Target)

- [ ] Lock-free data structures for audio thread (no mutex in real-time path)
- [ ] Pre-allocate ALL audio buffers at startup (zero runtime allocation)
- [ ] Object pooling for Chord/Note objects
- [ ] Avoid any system calls in the audio thread (no malloc, no I/O, no logging)
- [ ] Profile with Tracy Profiler (cross-platform real-time profiler)
- [ ] Automated latency benchmark: test on reference hardware, **98% of cycles < 5ms**
- [ ] Regression testing: ensure new features don't increase latency

### P2. CPU Optimization

- [ ] **SIMD Instructions**: use SSE/AVX for audio DSP and chroma feature computation
- [ ] **Cache-friendly data structures**: align to cache lines (64 bytes), SoA over AoS where applicable
- [ ] **Lazy evaluation**: only compute detailed analysis when user requests it
- [ ] **Branch prediction optimization**: arrange hot paths for predictable branches
- [ ] Idle CPU: **< 5%** | Active CPU: **< 15%** on minimum hardware
- [ ] GPU acceleration (TFLite GPU delegate) for ML inference in Phase 4

### P3. Memory Efficiency

- [ ] **Streaming file analysis**: 10-second chunks (never load entire file into RAM)
- [ ] **Memory-mapped files** for large MIDI files
- [ ] **Object pooling**: pre-allocate, reuse chord/note objects
- [ ] Target: **< 200MB RAM** (even for 2-hour audio files loaded)
- [ ] Target: **< 500MB RAM** absolute ceiling
- [ ] Profile with Instruments (macOS) / Visual Studio Profiler (Windows) / Valgrind (Linux)

### P4. File Processing Speed

- [ ] MIDI 3-min file: **< 3 seconds** (target < 5 seconds on min hardware)
- [ ] Audio 3-min file: **< 45 seconds** without GPU, **< 20 seconds** with GPU
- [ ] Demucs source separation: **< 10 seconds** (3-min file, with GPU)
- [ ] Process files in background thread — UI never blocks
- [ ] Progress indicator for long operations

### P5. UI Rendering Performance

- [ ] **60fps** consistent rendering (16.67ms per frame budget)
- [ ] Dirty-rect rendering: only repaint changed regions
- [ ] GPU-accelerated rendering via JUCE OpenGL renderer
- [ ] No GC pauses (C++ native UI, no JavaScript in hot path)
- [ ] Benchmark UI frame times, alert if any frame > 20ms

### P6. Continuous Profiling & Benchmarking

- [ ] Integrate Google Benchmark for performance regression testing
- [ ] Automated benchmark suite in CI:
  - [ ] Latency benchmark (MIDI input → detection output)
  - [ ] Throughput benchmark (file analysis speed)
  - [ ] Memory benchmark (peak RAM during analysis)
  - [ ] UI frame time benchmark
- [ ] Performance regression gate: fail CI if any metric degrades > 5%
- [ ] Tracy Profiler instrumentation in key code paths

---

## BEST-IN-CLASS ACCURACY — TARGETING 97%+ OVERALL

### A1. Western Chord Accuracy (Target: 97%+)

- [ ] 200+ chord templates covering all common and extended chords
- [ ] Multi-algorithm fusion with consensus voting
- [ ] Functional harmony context (not just note matching — understand musical grammar)
- [ ] Voice leading validation (chords must connect logically)
- [ ] Beat-aligned analysis (chords change on strong beats)
- [ ] Automated test suite: **1000+ labeled Western test cases**
- [ ] Test categories: pop/rock, jazz, classical, edge cases
- [ ] Ground truth from expert musician annotations

### A2. Raga Detection Accuracy (Target: 85%+ top-3)

- [ ] Phrase-based detection (pakad/sanchara matching) — NOT simple scale matching
- [ ] N-gram analysis with weighted scoring
- [ ] Forbidden note penalty system
- [ ] Pakad phrase bonus scoring
- [ ] Top-3 candidate display with confidence
- [ ] Automated test suite: **500+ Indian classical recordings**
- [ ] Test against similar raga pairs (hardest cases)
- [ ] Ground truth from consensus of 3+ tradition experts

### A3. Accuracy Improvement Strategies

- [ ] **Ensemble methods**: never rely on a single algorithm — always consensus vote
- [ ] **Context-aware detection**: use full harmonic/melodic context, not isolated moments
- [ ] **Retro-corrective analysis**: for file mode, do a second pass and fix inconsistencies
- [ ] **User feedback loop**: allow users to correct detections → feed into future training data
- [ ] **Continuous model updates**: retrain ML models with growing labeled dataset
- [ ] **A/B testing framework**: test new algorithms against baseline on full test suite before shipping

---

## ERROR HANDLING & GRACEFUL DEGRADATION

### E1. Failsafe Design

- [ ] If ML model fails to load → **fall back to rule-based detection** (still functional)
- [ ] If Demucs source separation fails → **process raw audio** (lower accuracy, still works)
- [ ] If MIDI device disconnects → **continue with last known state**, notify user
- [ ] If confidence below threshold → **display with warning** (amber/red), don't hide
- [ ] If Python interpreter fails → **pure C++ fallback** for critical paths

### E2. User Feedback on Errors

- [ ] All detections include confidence percentage
- [ ] Low-confidence: amber/red color coding
- [ ] Uncertain raga: show top-3 candidates, never force one answer
- [ ] File analysis errors: specific error messages with **suggested fixes**
- [ ] MIDI device issues: clear diagnostic messages

---

## TESTING STRATEGY — COMPREHENSIVE

### T1. Unit Tests (Catch2 + pytest)

- [ ] Chord Detection: test all 200+ chord types individually
- [ ] Raga Pattern Matching: test all pakad phrases in database
- [ ] N-gram Extraction: verify correct sequence detection
- [ ] Temporal Buffer: test anti-flicker logic with synthetic input
- [ ] Swara Mapping: test 12-to-22 shruti mapping
- [ ] Gamaka Classification: test each gamaka type detection
- [ ] Export: validate PDF, MusicXML, MIDI output format correctness

### T2. Integration Tests

- [ ] End-to-end: MIDI input → chord display pipeline
- [ ] End-to-end: file upload → analysis → export workflow
- [ ] Dual-brain coordination: both engines produce consistent results
- [ ] Thread safety: no data races under concurrent load

### T3. Fuzz Testing

- [ ] Fuzz MIDI input parser with random/malformed data
- [ ] Fuzz audio file parser with corrupt/truncated files
- [ ] Fuzz JSON raga database loader with malformed JSON

### T4. Performance Tests

- [ ] Latency regression tests (< 5ms)
- [ ] Memory regression tests (< 200MB)
- [ ] CPU regression tests (< 15% active)
- [ ] Frame time regression tests (< 16.67ms)

### T5. Accuracy Tests

- [ ] Western: 1000+ cases, 97%+ pass rate
- [ ] Indian: 500+ cases, 85%+ top-3 pass rate
- [ ] A/B comparison: new version vs previous version (no regression)

---

## BUSINESS MODEL & MONETIZATION

### B1. Pricing Tiers

- [ ] **Free:** Mode 1 (Jam Station), basic Western chords, 5 ragas — $0
- [ ] **Pro:** All modes, 50+ ragas, file analysis, exports, cloud sync — $12/month
- [ ] **Lifetime:** All Pro features, lifetime updates — $149
- [ ] **Plugin:** DAW plugin (VST3/AU) standalone — $79
- [ ] **Educational:** All features, verified student/teacher — 50% off

### B2. License Management

- [ ] Implement license key system (offline-capable)
- [ ] JUCE: use GPLv3 during dev; buy Indie license for commercial release ($40/mo)
- [ ] Audit all dependency licenses for commercial compatibility

---

## FUTURE PHASES (Post Phase 4)

### Phase 5+ Roadmap

- [ ] Cloud sync via Firebase (end-to-end encrypted, preferences + stats ONLY)
- [ ] Mac App Store + Microsoft Store distribution
- [ ] AAX plugin for Pro Tools
- [ ] GPU-accelerated inference (CUDA / Metal)
- [ ] 100+ raga database
- [ ] ML personalization: learns user style over time
- [ ] Mobile app (iOS/Android via JUCE)
- [ ] Web application (React + Web Audio)
- [ ] Community marketplace for raga database contributions
- [ ] Integration with music education platforms

---

## DEPENDENCY CHECKLIST

| Library          | Version | License          | Purpose                   | Integrated? |
| ---------------- | ------- | ---------------- | ------------------------- | ----------- |
| JUCE             | 8.x     | GPLv3/Commercial | Core audio/MIDI framework | [ ]         |
| pybind11         | 2.11+   | BSD              | C++/Python interop        | [ ]         |
| Music21          | 9.1+    | BSD              | Music theory analysis     | [ ]         |
| TensorFlow Lite  | 2.15+   | Apache 2.0       | ML inference              | [ ]         |
| CREPE            | 0.0.13+ | MIT              | Pitch tracking            | [ ]         |
| Essentia         | 2.1+    | AGPLv3           | Audio analysis            | [ ]         |
| Demucs           | 4.x     | MIT              | Source separation         | [ ]         |
| SQLite           | 3.40+   | Public Domain    | Local database            | [ ]         |
| SQLCipher        | latest  | BSD              | Encrypted SQLite          | [ ]         |
| Catch2           | 3.x     | BSL-1.0          | C++ testing               | [ ]         |
| tinyxml2         | 9.x     | Zlib             | XML parsing (MusicXML)    | [ ]         |
| libsndfile       | 1.2+    | LGPL 2.1         | Audio file I/O            | [ ]         |
| dr_libs          | latest  | Public Domain    | WAV/MP3 I/O (header-only) | [ ]         |
| libharu          | 2.4+    | Zlib             | PDF generation            | [ ]         |
| midifile         | latest  | BSD-2            | MIDI file I/O             | [ ]         |
| Google Benchmark | latest  | Apache 2.0       | Performance testing       | [ ]         |
| Tracy Profiler   | latest  | BSD              | Real-time profiling       | [ ]         |

---

## MINIMUM SYSTEM REQUIREMENTS

| Spec    | Minimum                              | Recommended              |
| ------- | ------------------------------------ | ------------------------ |
| CPU     | Intel i5 8th gen / Ryzen 5 3rd gen   | Intel i7 / Ryzen 7 + GPU |
| RAM     | 4 GB                                 | 8 GB                     |
| Storage | 500 MB                               | 1 GB                     |
| OS      | Windows 10 / macOS 11 / Ubuntu 20.04 | Latest versions          |

---

> **This is SAMVAD. The world's most accurate, most secure, most efficient chord and raga detection system.**  
> **Every checkbox above is a step toward building something that has never been built before.**
