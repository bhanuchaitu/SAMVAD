// ============================================================================
// SAMVAD — CLI Test Application (Phase 1)
// Console-based chord & raga detection for testing without GUI
// ============================================================================
#include "samvad/core/Engine.h"
#include "samvad/core/MidiInputHandler.h"
#include "samvad/core/StateManager.h"
#include "samvad/core/LatencyProfiler.h"
#include "samvad/core/UIMessageQueue.h"
#include "samvad/core/UIRenderer.h"
#include "samvad/western/ChordDetector.h"
#include "samvad/indian/RagaDetector.h"

#include <juce_core/juce_core.h>
#include <iostream>
#include <string>
#include <atomic>
#include <csignal>

static std::atomic<bool> gRunning{true};

void signalHandler(int)
{
    gRunning = false;
}

void printBanner()
{
    std::cout << R"(
  ____    _    __  ____     ___    ____
 / ___|  / \  |  \/  \ \   / / \  |  _ \
 \___ \ / _ \ | |\/| |\ \ / / _ \ | | | |
  ___) / ___ \| |  | | \ V / ___ \| |_| |
 |____/_/   \_\_|  |_|  \_/_/   \_\____/

  Intelligent Chord & Raga Detection System
  Phase 1 — Console Test Application
  ==========================================
)" << std::endl;
}

void printUsage()
{
    std::cout << "Commands:\n"
              << "  midi list     — List available MIDI devices\n"
              << "  midi open N   — Open MIDI device #N\n"
              << "  midi close    — Close MIDI device\n"
              << "  test chord    — Run chord detection test\n"
              << "  test raga     — Run raga detection test\n"
              << "  status        — Show engine status\n"
              << "  latency       — Print latency profiler report\n"
              << "  latency log F — Enable CSV logging to file F\n"
              << "  latency clear — Reset latency profiler stats\n"
              << "  quit          — Exit\n"
              << std::endl;
}

void runChordTest()
{
    using namespace samvad;

    ChordDetector detector;

    struct TestCase
    {
        std::string name;
        PitchClassSet pcs;
        PitchClass bass;
    };

    auto makePCS = [](std::initializer_list<int> notes)
    {
        PitchClassSet pcs;
        for (int n : notes)
            pcs.set(static_cast<PitchClass>(n % 12));
        return pcs;
    };

    std::vector<TestCase> tests = {
        {"C Major (C-E-G)", makePCS({0, 4, 7}), PitchClass::C},
        {"A Minor (A-C-E)", makePCS({9, 0, 4}), PitchClass::A},
        {"G7 (G-B-D-F)", makePCS({7, 11, 2, 5}), PitchClass::G},
        {"Dm7 (D-F-A-C)", makePCS({2, 5, 9, 0}), PitchClass::D},
        {"Bb Maj (Bb-D-F)", makePCS({10, 2, 5}), PitchClass::As},
        {"F#dim (F#-A-C)", makePCS({6, 9, 0}), PitchClass::Fs},
        {"Cmaj7 (C-E-G-B)", makePCS({0, 4, 7, 11}), PitchClass::C},
        {"E7 (E-G#-B-D)", makePCS({4, 8, 11, 2}), PitchClass::E},
        {"Am7 (A-C-E-G)", makePCS({9, 0, 4, 7}), PitchClass::A},
        {"Dsus4 (D-G-A)", makePCS({2, 7, 9}), PitchClass::D},
        {"Csus2 (C-D-G)", makePCS({0, 2, 7}), PitchClass::C},
        {"Bdim7 (B-D-F-Ab)", makePCS({11, 2, 5, 8}), PitchClass::B},
    };

    std::cout << "\n===== CHORD DETECTION TEST =====\n\n";
    std::cout << "  Input               → Detected          (Conf)\n";
    std::cout << "  ───────────────────────────────────────────────\n";

    for (const auto &test : tests)
    {
        Chord result = detector.detect(test.pcs, test.bass);
        std::string detected = result.name();
        float conf = result.confidence;

        char confStr[16];
        std::snprintf(confStr, sizeof(confStr), "%.0f%%", conf * 100.0f);

        std::cout << "  " << test.name;
        // Pad to 20 chars
        for (size_t i = test.name.size(); i < 22; ++i)
            std::cout << ' ';
        std::cout << "→ " << detected;
        for (size_t i = detected.size(); i < 18; ++i)
            std::cout << ' ';
        std::cout << "(" << confStr << ")\n";
    }
    std::cout << std::endl;
}

void runRagaTest()
{
    using namespace samvad;

    RagaDetectorConfig config;
    config.tonicPitchClass = PitchClass::C;
    config.confidenceThreshold = 0.05f;
    config.maxCandidates = 3;
    RagaDetector detector(config);

    // Simulate a Yaman phrase: Ni Ri Ga ma Pa Dha Ni Sa
    std::vector<std::pair<uint8_t, std::string>> yamanPhrase = {
        {71, "Ni"}, {62, "Ri"}, {64, "Ga"}, {66, "ma"}, {67, "Pa"}, {69, "Dha"}, {71, "Ni"}, {72, "Sa"}, {71, "Ni"}, {69, "Dha"}, {67, "Pa"}, {66, "ma"}, {64, "Ga"}, {62, "Ri"}, {60, "Sa"}};

    std::cout << "\n===== RAGA DETECTION TEST =====\n\n";
    std::cout << "  Simulating Yaman phrase: ";
    for (const auto &[note, name] : yamanPhrase)
    {
        std::cout << name << " ";
    }
    std::cout << "\n\n";

    double timestamp = 0.0;
    for (const auto &[note, name] : yamanPhrase)
    {
        NoteEvent event;
        event.note = note;
        event.velocity = 80;
        event.isNoteOn = true;
        event.timestamp = timestamp;
        detector.processNote(event);
        timestamp += 0.2;
    }

    auto result = detector.detect();

    if (result.topCandidates.empty())
    {
        std::cout << "  No raga candidates detected.\n";
    }
    else
    {
        std::cout << "  Top candidates:\n";
        for (size_t i = 0; i < result.topCandidates.size(); ++i)
        {
            const auto &c = result.topCandidates[i];
            char confStr[16];
            std::snprintf(confStr, sizeof(confStr), "%.1f%%", c.confidence * 100.0f);
            std::cout << "    " << (i + 1) << ". " << c.ragaId
                      << " (" << confStr << ")";
            if (c.hasForbiddenNotes)
                std::cout << " [has forbidden notes]";
            std::cout << "\n";
        }
    }
    std::cout << std::endl;
}

int main(int /*argc*/, char * /*argv*/[])
{
    // Initialize JUCE MessageManager for non-GUI use
    juce::ScopedJuceInitialiser_GUI juceInit;

    std::signal(SIGINT, signalHandler);

    printBanner();

    samvad::Engine engine;
    samvad::MidiInputHandler midiHandler;
    samvad::StateManager stateManager;

    // UI message queue and renderer for Thread 4
    samvad::UIMessageQueue uiMessageQueue(4096);
    engine.setUIMessageQueue(&uiMessageQueue);

    samvad::UIRenderer uiRenderer;
    uiRenderer.initialize(&uiMessageQueue);
    uiRenderer.setRenderCallback([](const samvad::UIDisplayState &state, double /*frameDeltaMs*/)
                                 {
        // In Phase 1 CLI mode, render is minimal — just log updates
        // Full GUI rendering will be in Phase 2
        (void)state; });

    // Set up detection callback
    engine.setDetectionCallback([](const samvad::DetectionResult &result)
                                {
        if (result.chord.isValid()) {
            std::cout << "\r  🎵 " << result.chord.name()
                      << " (conf: " << static_cast<int>(result.chord.confidence * 100)
                      << "%, latency: " << result.latencyMs << "ms)     " << std::flush;
        } });

    // Connect MIDI input to engine
    midiHandler.setNoteEventCallback([&engine](const samvad::NoteEvent &event)
                                     { engine.processNoteEvent(event); });

    // Initialize engine
    samvad::EngineConfig engineConfig;
    engine.initialize(engineConfig);

    printUsage();

    std::string line;
    while (gRunning)
    {
        std::cout << "> " << std::flush;
        if (!std::getline(std::cin, line))
            break;
        if (line.empty())
            continue;

        if (line == "quit" || line == "exit" || line == "q")
        {
            break;
        }
        else if (line == "midi list")
        {
            auto devices = midiHandler.getAvailableDevices();
            if (devices.empty())
            {
                std::cout << "  No MIDI devices found.\n";
            }
            else
            {
                for (size_t i = 0; i < devices.size(); ++i)
                {
                    std::cout << "  [" << i << "] " << devices[i] << "\n";
                }
            }
        }
        else if (line.substr(0, 9) == "midi open")
        {
            int idx = std::stoi(line.substr(10));
            if (midiHandler.openDevice(idx))
            {
                engine.start();
                std::cout << "  Opened: " << midiHandler.getCurrentDeviceName()
                          << " — Engine started.\n";
            }
            else
            {
                std::cout << "  Failed to open device.\n";
            }
        }
        else if (line == "midi close")
        {
            engine.stop();
            midiHandler.closeDevice();
            std::cout << "  MIDI closed, engine stopped.\n";
        }
        else if (line == "test chord")
        {
            runChordTest();
        }
        else if (line == "test raga")
        {
            runRagaTest();
        }
        else if (line == "status")
        {
            std::cout << "  Engine running: " << (engine.isRunning() ? "yes" : "no") << "\n"
                      << "  MIDI device: " << (midiHandler.isDeviceOpen() ? midiHandler.getCurrentDeviceName() : "none") << "\n"
                      << "  Avg latency: " << engine.getAverageLatencyMs() << " ms\n"
                      << "  Max latency: " << engine.getMaxLatencyMs() << " ms\n";
        }
        else if (line == "latency")
        {
            engine.getLatencyProfiler().printReport();
        }
        else if (line.substr(0, 11) == "latency log")
        {
            std::string logFile = line.substr(12);
            if (!logFile.empty())
            {
                engine.getLatencyProfiler().enableFileLogging(logFile);
                std::cout << "  Latency logging to: " << logFile << "\n";
            }
            else
            {
                std::cout << "  Usage: latency log <filename>\n";
            }
        }
        else if (line == "latency clear")
        {
            engine.getLatencyProfiler().reset();
            std::cout << "  Latency profiler stats cleared.\n";
        }
        else if (line == "help")
        {
            printUsage();
        }
        else
        {
            std::cout << "  Unknown command. Type 'help' or see usage above.\n";
        }
    }

    engine.stop();
    uiRenderer.stop();
    midiHandler.closeDevice();
    std::cout << "\nSAMVAD shut down cleanly.\n";
    return 0;
}
