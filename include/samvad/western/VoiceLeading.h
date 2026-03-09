// ============================================================================
// SAMVAD — VoiceLeading.h  (Phase 2)
// Analyzes voice-leading quality between consecutive chords
// ============================================================================
#pragma once

#include "samvad/common/MusicTypes.h"
#include <vector>
#include <string>
#include <array>

namespace samvad
{

  enum class VoiceLeadingQuality
  {
    Excellent = 0, // Smooth motion, minimal distance
    Good,          // Mostly stepwise
    Fair,          // Some leaps
    Poor           // Large leaps, parallel 5ths/8ths
  };

  struct VoiceMotion
  {
    int semitones;    // Signed movement of this voice
    bool contrary;    // True if this voice moves against the bass
    bool parallel5th; // Parallel 5th with another voice
    bool parallel8th; // Parallel 8th/unison
  };

  struct VoiceLeadingResult
  {
    VoiceLeadingQuality quality = VoiceLeadingQuality::Fair;
    float rating = 0.0f; // 0 (poor) – 1 (excellent)
    int totalMotion = 0; // Sum of |semitone| movements
    bool hasParallel5ths = false;
    bool hasParallel8ths = false;
    bool hasAntiParallel = false;
    std::vector<VoiceMotion> voiceMotions; // per-voice
    std::string description;               // Human-readable summary
  };

  class VoiceLeading
  {
  public:
    VoiceLeading();

    // ---- Primary API ---------------------------------------------------

    /// Analyze voice-leading between two 4-note chords (SATB or similar).
    [[nodiscard]] VoiceLeadingResult analyze(
        const std::array<uint8_t, 4> &chord1,
        const std::array<uint8_t, 4> &chord2) const;

    /// Analyze between two Chord objects (uses pitch classes, approximate).
    [[nodiscard]] VoiceLeadingResult analyzeChords(
        const Chord &from, const Chord &to) const;

    /// Check for parallel perfect 5ths between two voice-pairs.
    [[nodiscard]] static bool hasParallel5ths(
        const std::array<uint8_t, 4> &c1,
        const std::array<uint8_t, 4> &c2);

    /// Check for parallel perfect octaves.
    [[nodiscard]] static bool hasParallel8ths(
        const std::array<uint8_t, 4> &c1,
        const std::array<uint8_t, 4> &c2);

    // ---- Configuration -------------------------------------------------
    void setPreferContrary(bool prefer); // default true
    void setMaxLeapSemitones(int max);   // default 7

  private:
    bool preferContrary_ = true;
    int maxLeap_ = 7;

    [[nodiscard]] float computeRating(const VoiceLeadingResult &r) const;
  };

} // namespace samvad
