# SAMVAD — Intelligent Chord & Raga Detection System

> Real-time MIDI analysis for Western chord detection and Indian raga identification.

## Overview

SAMVAD is a dual-brain music analysis engine that simultaneously detects:

- **Western Brain**: Chords (200+ types), inversions, Roman numeral analysis
- **Indian Brain**: Ragas (20+ built-in), swara mapping, n-gram phrase matching, gamaka detection

Built for **<5ms latency** with a lock-free, multi-threaded C++20 architecture.

## Architecture

```
MIDI Input → Lock-Free Queue → ┬─ Western Brain (Chord Detection)  ─┐
                                ├─ Indian Brain  (Raga Detection)   ─┤
                                └─ Temporal Buffer (Anti-Flicker)    ─┘→ Result
```

- **5-thread model**: Audio/MIDI, Western Brain, Indian Brain, UI, File Processing
- **Lock-free SPSC queues** for zero-allocation inter-thread communication
- **Object pools** for pre-allocated detection results
- **200ms temporal buffer** with consensus voting to prevent flickering

## Tech Stack

| Component       | Technology      |
| --------------- | --------------- |
| Language        | C++20           |
| Audio Framework | JUCE 8.x        |
| Python Bridge   | pybind11 2.13.6 |
| Testing         | Catch2 3.7.1    |
| Build System    | CMake 3.20+     |

## Build Instructions

### Prerequisites

- CMake 3.20+
- C++20 compiler (GCC 11+, Clang 14+, MSVC 2022+)
- Git (for FetchContent dependencies)
- Python 3.8+ (optional, for pybind11 integration)

### Build

```bash
# Clone
git clone https://github.com/your-username/SAMVAD.git
cd SAMVAD

# Configure
cmake -B build -DCMAKE_BUILD_TYPE=Release

# Build
cmake --build build --config Release -j$(nproc)

# Run tests
cd build && ctest --output-on-failure

# Run CLI
./build/bin/samvad_cli
```

### Build Options

| Option                   | Default    | Description                             |
| ------------------------ | ---------- | --------------------------------------- |
| `SAMVAD_ENABLE_PYTHON`   | ON         | Enable embedded Python via pybind11     |
| `SAMVAD_USE_SYSTEM_JUCE` | OFF        | Use system JUCE instead of FetchContent |
| `SAMVAD_ENABLE_ASAN`     | ON (Debug) | AddressSanitizer                        |
| `SAMVAD_ENABLE_TSAN`     | OFF        | ThreadSanitizer                         |
| `SAMVAD_ENABLE_UBSAN`    | ON (Debug) | UndefinedBehaviorSanitizer              |

### Windows (MSVC)

```powershell
cmake -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
.\build\bin\Release\samvad_cli.exe
```

## CLI Usage

```
> midi list          # List MIDI devices
> midi open 0        # Open device #0
> test chord         # Run chord detection tests
> test raga          # Run raga detection tests
> status             # Show engine stats
> quit               # Exit
```

## Project Structure

```
SAMVAD/
├── CMakeLists.txt           # Build system
├── include/samvad/
│   ├── common/MusicTypes.h  # Core types (PitchClass, Chord, Swara, etc.)
│   ├── core/
│   │   ├── Engine.h         # Main orchestrator
│   │   ├── LockFreeQueue.h  # SPSC ring buffer
│   │   ├── ObjectPool.h     # Pre-allocated pool
│   │   ├── TemporalBuffer.h # Anti-flicker engine
│   │   ├── MidiInputHandler.h
│   │   ├── AudioInputHandler.h
│   │   ├── StateManager.h   # JUCE ValueTree state
│   │   └── ThreadPool.h
│   ├── western/
│   │   ├── ChordDetector.h  # Template matching
│   │   ├── ChordTemplates.h # 200+ chord types
│   │   ├── PitchClassSet.h  # PCS utilities
│   │   ├── RootDetector.h   # Root finding
│   │   └── FunctionalHarmony.h  # Roman numerals
│   └── indian/
│       ├── RagaDetector.h   # Indian Brain orchestrator
│       ├── SwaraMapper.h    # Pitch → Swara mapping
│       ├── NGramAnalyzer.h  # Phrase-based identification
│       ├── GamakaDetector.h # Ornamentation detection
│       └── RagaDatabase.h   # 20+ raga definitions
├── src/                     # Implementation files
├── tests/                   # Catch2 unit tests
└── .github/workflows/       # CI/CD
```

## Security

- Stack protection (`-fstack-protector-strong`)
- FORTIFY_SOURCE level 2
- Position-independent executables (PIE)
- Control Flow Guard (MSVC)
- AddressSanitizer + UBSan in debug builds

## License

MIT License — See [LICENSE](LICENSE) for details.

## Phase Roadmap

- [x] **Phase 1**: Core engine, chord detection, raga detection, temporal buffer
- [ ] **Phase 2**: JUCE GUI, MIDI file import, Python/Music21 integration
- [ ] **Phase 3**: ML enhancement, microtonality, performance optimization
- [ ] **Phase 4**: VST3/AU plugin, cloud features, documentation
