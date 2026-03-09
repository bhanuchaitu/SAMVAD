// ============================================================================
// SAMVAD — KeyDetector.h  (Phase 2)
// Krumhansl-Schmuckler key detection from pitch-class profiles
// ============================================================================
#pragma once

#include "samvad/common/MusicTypes.h"
#include <array>
#include <vector>
#include <string>

namespace samvad
{

  struct KeyResult
  {
    PitchClass root = PitchClass::C;
    bool isMinor = false;
    float confidence = 0.0f; // 0–1 (correlation strength)
    std::string name;        // e.g. "G major", "E minor"
  };

  class KeyDetector
  {
  public:
    KeyDetector();

    // ---- Primary API ---------------------------------------------------

    /// Detect key from a pitch-class duration vector (12 values, seconds).
    /// Uses Krumhansl-Schmuckler 1990 key profiles.
    [[nodiscard]] KeyResult detect(
        const std::array<float, 12> &pcDurations) const;

    /// Detect key from a list of MIDI note numbers (equal durations assumed).
    [[nodiscard]] KeyResult detectFromNotes(
        const std::vector<uint8_t> &midiNotes) const;

    /// Detect key from a PitchClassSet (binary presence, equal duration).
    [[nodiscard]] KeyResult detectFromPCS(const PitchClassSet &pcs) const;

    /// Detect key from chord sequence (sums root + chord tones).
    [[nodiscard]] KeyResult detectFromChords(
        const std::vector<Chord> &chords) const;

    // ---- Top-N candidates ---------------------------------------------

    /// Return top N key candidates sorted by confidence descending.
    [[nodiscard]] std::vector<KeyResult> topCandidates(
        const std::array<float, 12> &pcDurations,
        int n = 3) const;

    // ---- Modulation tracking ------------------------------------------

    /// Feed the detector continuously and ask for a possible key change.
    void feed(const std::array<float, 12> &windowPCDurations);
    [[nodiscard]] bool hasModulation() const;
    [[nodiscard]] KeyResult currentKey() const;
    void reset();

    // ---- Helpers -------------------------------------------------------
    [[nodiscard]] static std::string keyName(PitchClass root, bool isMinor);

    // Krumhansl-Schmuckler profiles (public for testing)
    static constexpr std::array<float, 12> kMajorProfile = {
        6.35f, 2.23f, 3.48f, 2.33f, 4.38f, 4.09f,
        2.52f, 5.19f, 2.39f, 3.66f, 2.29f, 2.88f};
    static constexpr std::array<float, 12> kMinorProfile = {
        6.33f, 2.68f, 3.52f, 5.38f, 2.60f, 3.53f,
        2.54f, 4.75f, 3.98f, 2.69f, 3.34f, 3.17f};

  private:
    float correlate(const std::array<float, 12> &pcDur,
                    const std::array<float, 12> &profile,
                    int rotation) const;

    // Modulation tracking
    std::vector<KeyResult> history_;
    KeyResult currentKey_;
    static constexpr int kHistoryWindow = 8;
  };

} // namespace samvad
