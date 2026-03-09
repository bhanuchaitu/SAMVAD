// ============================================================================
// SAMVAD — StreamingAnalyzer.cpp
// Process large files in 10-second chunks with overlap
// ============================================================================
#include "samvad/core/StreamingAnalyzer.h"
#include "samvad/core/MemoryMappedFile.h"
#include "samvad/western/ChordDetector.h"

#include <chrono>
#include <thread>
#include <algorithm>
#include <cstring>

namespace samvad
{

    StreamingAnalyzer::StreamingAnalyzer(StreamingConfig config)
        : config_(std::move(config))
    {
    }

    StreamingAnalyzer::~StreamingAnalyzer()
    {
        cancel();
    }

    std::vector<Chord> StreamingAnalyzer::analyzeMidiFile(const std::string &filePath)
    {
        using Clock = std::chrono::high_resolution_clock;
        auto totalStart = Clock::now();

        // Memory-map the file
        MemoryMappedFile mmFile;
        if (!mmFile.open(filePath))
        {
            return {};
        }

        std::vector<Chord> allChords;
        running_ = true;
        cancelled_ = false;
        paused_ = false;

        // Parse the entire MIDI file to get note events with timestamps
        auto allEvents = parseMidiChunk(mmFile.data(), mmFile.size(), 0.0);
        if (allEvents.empty())
        {
            running_ = false;
            return {};
        }

        // Determine total duration
        double totalDuration = 0.0;
        for (const auto &evt : allEvents)
        {
            totalDuration = std::max(totalDuration, evt.timestamp);
        }
        totalDuration += 1.0; // Add padding

        // Calculate chunks
        size_t totalChunks = static_cast<size_t>(
            std::ceil(totalDuration / config_.chunkDurationSec));
        if (totalChunks == 0)
            totalChunks = 1;

        // Process each chunk
        for (size_t chunkIdx = 0; chunkIdx < totalChunks; ++chunkIdx)
        {
            if (cancelled_)
                break;

            // Wait while paused
            while (paused_ && !cancelled_)
            {
                std::this_thread::sleep_for(std::chrono::milliseconds(50));
            }
            if (cancelled_)
                break;

            double startTime = chunkIdx * config_.chunkDurationSec;
            double endTime = startTime + config_.chunkDurationSec + config_.overlapSec;

            // Filter events for this chunk
            std::vector<NoteEvent> chunkEvents;
            for (const auto &evt : allEvents)
            {
                if (evt.timestamp >= startTime && evt.timestamp < endTime)
                {
                    chunkEvents.push_back(evt);
                }
            }

            // Analyze this chunk
            auto chunk = analyzeChunk(chunkEvents, chunkIdx, startTime,
                                      std::min(endTime, totalDuration));

            // Collect chords (skip overlap region duplicates)
            for (const auto &chord : chunk.detectedChords)
            {
                double chordEnd = startTime + config_.chunkDurationSec;
                if (chord.timestamp < chordEnd || chunkIdx == totalChunks - 1)
                {
                    allChords.push_back(chord);
                }
            }

            // Update progress
            progress_ = static_cast<float>(chunkIdx + 1) / static_cast<float>(totalChunks);

            if (progressCallback_)
            {
                auto elapsed = std::chrono::duration<double, std::milli>(
                                   Clock::now() - totalStart)
                                   .count();
                progressCallback_(chunkIdx + 1, totalChunks, elapsed);
            }
        }

        running_ = false;
        progress_ = cancelled_ ? progress_.load() : 1.0f;
        return allChords;
    }

    void StreamingAnalyzer::startAsync(const std::string &filePath,
                                       ChunkResultCallback onChunkComplete)
    {
        if (running_)
            return;

        // Launch in a detached thread (in real app, use ThreadPool)
        std::thread([this, filePath, onChunkComplete]()
                    {
            using Clock = std::chrono::high_resolution_clock;
            auto totalStart = Clock::now();

            MemoryMappedFile mmFile;
            if (!mmFile.open(filePath))
            {
                running_ = false;
                return;
            }

            running_ = true;
            cancelled_ = false;
            paused_ = false;

            auto allEvents = parseMidiChunk(mmFile.data(), mmFile.size(), 0.0);
            if (allEvents.empty())
            {
                running_ = false;
                return;
            }

            double totalDuration = 0.0;
            for (const auto& evt : allEvents)
            {
                totalDuration = std::max(totalDuration, evt.timestamp);
            }
            totalDuration += 1.0;

            size_t totalChunks = static_cast<size_t>(
                std::ceil(totalDuration / config_.chunkDurationSec));
            if (totalChunks == 0) totalChunks = 1;

            for (size_t chunkIdx = 0; chunkIdx < totalChunks; ++chunkIdx)
            {
                if (cancelled_) break;

                while (paused_ && !cancelled_)
                {
                    std::this_thread::sleep_for(std::chrono::milliseconds(50));
                }
                if (cancelled_) break;

                double startTime = chunkIdx * config_.chunkDurationSec;
                double endTime = startTime + config_.chunkDurationSec + config_.overlapSec;

                std::vector<NoteEvent> chunkEvents;
                for (const auto& evt : allEvents)
                {
                    if (evt.timestamp >= startTime && evt.timestamp < endTime)
                    {
                        chunkEvents.push_back(evt);
                    }
                }

                auto chunk = analyzeChunk(chunkEvents, chunkIdx, startTime,
                                           std::min(endTime, totalDuration));

                if (onChunkComplete)
                {
                    onChunkComplete(chunk);
                }

                progress_ = static_cast<float>(chunkIdx + 1) / static_cast<float>(totalChunks);

                if (progressCallback_)
                {
                    auto elapsed = std::chrono::duration<double, std::milli>(
                        Clock::now() - totalStart).count();
                    progressCallback_(chunkIdx + 1, totalChunks, elapsed);
                }
            }

            running_ = false; })
            .detach();
    }

    void StreamingAnalyzer::pause()
    {
        if (running_)
            paused_ = true;
    }

    void StreamingAnalyzer::resume()
    {
        paused_ = false;
    }

    void StreamingAnalyzer::cancel()
    {
        cancelled_ = true;
        paused_ = false;
        // Give time for thread to exit
        int maxWait = 100;
        while (running_ && maxWait-- > 0)
        {
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
    }

    bool StreamingAnalyzer::isRunning() const { return running_; }
    bool StreamingAnalyzer::isPaused() const { return paused_; }
    float StreamingAnalyzer::progress() const { return progress_; }

    void StreamingAnalyzer::setProgressCallback(StreamingProgressCallback callback)
    {
        progressCallback_ = std::move(callback);
    }

    void StreamingAnalyzer::setConfig(const StreamingConfig &config) { config_ = config; }
    const StreamingConfig &StreamingAnalyzer::getConfig() const { return config_; }

    // ---- Private helpers ----

    std::vector<NoteEvent> StreamingAnalyzer::parseMidiChunk(
        const uint8_t *data, size_t size, double startTimeSec)
    {
        // Basic MIDI file parser: handles standard MIDI file format 0 and 1
        // This is a simplified parser — full parser would use a library like midifile
        std::vector<NoteEvent> events;

        if (!data || size < 14)
            return events; // Minimum MIDI header size

        // Check MIDI header "MThd"
        if (data[0] != 'M' || data[1] != 'T' || data[2] != 'h' || data[3] != 'd')
            return events;

        // Read header
        uint16_t format = static_cast<uint16_t>((data[8] << 8) | data[9]);
        (void)format; // MIDI format type (0/1/2) — not needed for event extraction
        uint16_t numTracks = static_cast<uint16_t>((data[10] << 8) | data[11]);
        uint16_t ticksPerBeat = static_cast<uint16_t>((data[12] << 8) | data[13]);

        if (ticksPerBeat == 0)
            return events;

        // Default tempo: 120 BPM = 500000 microseconds per beat
        double microsecondsPerBeat = 500000.0;
        double tickDuration = microsecondsPerBeat / (ticksPerBeat * 1000000.0); // seconds per tick

        size_t pos = 14; // After MThd header

        for (uint16_t track = 0; track < numTracks && pos < size; ++track)
        {
            // Check track header "MTrk"
            if (pos + 8 > size)
                break;
            if (data[pos] != 'M' || data[pos + 1] != 'T' ||
                data[pos + 2] != 'r' || data[pos + 3] != 'k')
                break;

            uint32_t trackLen = (static_cast<uint32_t>(data[pos + 4]) << 24) |
                                (static_cast<uint32_t>(data[pos + 5]) << 16) |
                                (static_cast<uint32_t>(data[pos + 6]) << 8) |
                                static_cast<uint32_t>(data[pos + 7]);
            pos += 8;

            size_t trackEnd = pos + trackLen;
            if (trackEnd > size)
                trackEnd = size;

            double currentTime = startTimeSec;
            uint8_t runningStatus = 0;

            while (pos < trackEnd)
            {
                // Read variable-length delta time
                uint32_t deltaTime = 0;
                while (pos < trackEnd)
                {
                    uint8_t byte = data[pos++];
                    deltaTime = (deltaTime << 7) | (byte & 0x7F);
                    if (!(byte & 0x80))
                        break;
                }

                currentTime += deltaTime * tickDuration;

                if (pos >= trackEnd)
                    break;

                uint8_t statusByte = data[pos];

                // Handle meta events
                if (statusByte == 0xFF)
                {
                    pos++; // skip 0xFF
                    if (pos >= trackEnd)
                        break;
                    uint8_t metaType = data[pos++];

                    // Read length
                    uint32_t metaLen = 0;
                    while (pos < trackEnd)
                    {
                        uint8_t byte = data[pos++];
                        metaLen = (metaLen << 7) | (byte & 0x7F);
                        if (!(byte & 0x80))
                            break;
                    }

                    // Handle tempo change
                    if (metaType == 0x51 && metaLen == 3 && pos + 3 <= trackEnd)
                    {
                        microsecondsPerBeat =
                            static_cast<double>(
                                (static_cast<uint32_t>(data[pos]) << 16) |
                                (static_cast<uint32_t>(data[pos + 1]) << 8) |
                                static_cast<uint32_t>(data[pos + 2]));
                        tickDuration = microsecondsPerBeat / (ticksPerBeat * 1000000.0);
                    }

                    pos += metaLen;
                    continue;
                }

                // Handle SysEx
                if (statusByte == 0xF0 || statusByte == 0xF7)
                {
                    pos++;
                    uint32_t sysexLen = 0;
                    while (pos < trackEnd)
                    {
                        uint8_t byte = data[pos++];
                        sysexLen = (sysexLen << 7) | (byte & 0x7F);
                        if (!(byte & 0x80))
                            break;
                    }
                    pos += sysexLen;
                    continue;
                }

                // Handle MIDI channel messages
                if (statusByte & 0x80)
                {
                    runningStatus = statusByte;
                    pos++;
                }
                // else: use running status

                uint8_t msgType = runningStatus & 0xF0;
                uint8_t channel = runningStatus & 0x0F;

                if (msgType == 0x90 || msgType == 0x80)
                {
                    // Note On / Note Off
                    if (pos + 1 >= trackEnd)
                        break;
                    uint8_t note = data[pos++];
                    uint8_t velocity = data[pos++];

                    NoteEvent event;
                    event.note = note & 0x7F;
                    event.velocity = velocity & 0x7F;
                    event.isNoteOn = (msgType == 0x90 && velocity > 0);
                    event.timestamp = currentTime;
                    event.channel = channel;
                    events.push_back(event);
                }
                else if (msgType == 0xA0 || msgType == 0xB0 || msgType == 0xE0)
                {
                    // Aftertouch, CC, Pitch Bend (2 data bytes)
                    pos += 2;
                }
                else if (msgType == 0xC0 || msgType == 0xD0)
                {
                    // Program Change, Channel Pressure (1 data byte)
                    pos += 1;
                }
            }

            pos = trackEnd;
        }

        // Sort by timestamp
        std::sort(events.begin(), events.end(),
                  [](const NoteEvent &a, const NoteEvent &b)
                  { return a.timestamp < b.timestamp; });

        return events;
    }

    AnalysisChunk StreamingAnalyzer::analyzeChunk(
        const std::vector<NoteEvent> &events,
        size_t chunkIndex,
        double startTime, double endTime)
    {
        AnalysisChunk chunk;
        chunk.chunkIndex = chunkIndex;
        chunk.startTimeSec = startTime;
        chunk.endTimeSec = endTime;
        chunk.events = events;

        // Detect chords within this chunk using the ChordDetector
        ChordDetector detector;
        ActiveNoteState state;

        double lastChordTime = startTime;
        Chord currentChord;
        bool hasChord = false;

        for (const auto &event : events)
        {
            if (event.isNoteOn && event.velocity > 0)
            {
                state.noteOn(event.note, event.velocity);
            }
            else
            {
                state.noteOff(event.note);
            }

            // Try to detect chord when we have enough notes
            auto pcs = state.toPitchClassSet();
            if (pcs.count() >= 2)
            {
                auto bassPC = static_cast<PitchClass>(state.lowestNote() % NUM_PITCH_CLASSES);
                Chord detected = detector.detect(pcs, bassPC);
                detected.timestamp = event.timestamp;

                if (detected.isValid())
                {
                    // Only add if chord changed
                    if (!hasChord ||
                        detected.root != currentChord.root ||
                        detected.quality != currentChord.quality)
                    {
                        if (hasChord)
                        {
                            currentChord.duration = event.timestamp - lastChordTime;
                            chunk.detectedChords.push_back(currentChord);
                        }
                        currentChord = detected;
                        lastChordTime = event.timestamp;
                        hasChord = true;
                    }
                }
            }
        }

        // Add final chord
        if (hasChord)
        {
            currentChord.duration = endTime - lastChordTime;
            chunk.detectedChords.push_back(currentChord);
        }

        chunk.isComplete = true;
        return chunk;
    }

} // namespace samvad
