// ============================================================================
// SAMVAD — KeyDetector.cpp  (Phase 2)
// Krumhansl-Schmuckler key detection
// ============================================================================
#include "samvad/western/KeyDetector.h"
#include <algorithm>
#include <numeric>
#include <cmath>
#include <sstream>

namespace samvad
{

  KeyDetector::KeyDetector()
  {
    currentKey_.root = PitchClass::C;
    currentKey_.isMinor = false;
    currentKey_.confidence = 0.0f;
    currentKey_.name = "C major";
  }

  // ---- Pearson correlation (rotation = key root offset) ------------------

  float KeyDetector::correlate(
      const std::array<float, 12> &pcDur,
      const std::array<float, 12> &profile,
      int rotation) const
  {
    // Compute mean of pcDur and profile
    float meanD = 0.0f, meanP = 0.0f;
    for (int i = 0; i < 12; ++i)
    {
      meanD += pcDur[i];
      meanP += profile[(i - rotation + 12) % 12];
    }
    meanD /= 12.0f;
    meanP /= 12.0f;

    float cov = 0.0f, varD = 0.0f, varP = 0.0f;
    for (int i = 0; i < 12; ++i)
    {
      float dD = pcDur[i] - meanD;
      // Rotate profile so that profile[0] aligns with key root:
      //   weight for pc i in key `rotation` = profile[(i - rotation + 12) % 12]
      float dP = profile[(i - rotation + 12) % 12] - meanP;
      cov += dD * dP;
      varD += dD * dD;
      varP += dP * dP;
    }

    float denom = std::sqrt(varD * varP);
    if (denom < 1e-6f)
      return 0.0f;
    return cov / denom;
  }

  // ---- Primary detect ----------------------------------------------------

  KeyResult KeyDetector::detect(const std::array<float, 12> &pcDurations) const
  {
    auto candidates = topCandidates(pcDurations, 1);
    if (candidates.empty())
    {
      KeyResult r;
      r.name = "C major";
      return r;
    }
    return candidates[0];
  }

  std::vector<KeyResult> KeyDetector::topCandidates(
      const std::array<float, 12> &pcDurations, int n) const
  {
    std::vector<KeyResult> results;
    results.reserve(24);

    for (int root = 0; root < 12; ++root)
    {
      // Major
      {
        KeyResult r;
        r.root = static_cast<PitchClass>(root);
        r.isMinor = false;
        r.confidence = correlate(pcDurations, kMajorProfile, root);
        r.name = keyName(r.root, false);
        results.push_back(r);
      }
      // Minor
      {
        KeyResult r;
        r.root = static_cast<PitchClass>(root);
        r.isMinor = true;
        r.confidence = correlate(pcDurations, kMinorProfile, root);
        r.name = keyName(r.root, true);
        results.push_back(r);
      }
    }

    // Sort by confidence descending
    std::sort(results.begin(), results.end(),
              [](const KeyResult &a, const KeyResult &b)
              {
                return a.confidence > b.confidence;
              });

    // Normalize to 0–1 range based on max possible correlation ≈ 1.0
    // Clamp negative values to 0
    for (auto &r : results)
      r.confidence = std::clamp((r.confidence + 1.0f) / 2.0f, 0.0f, 1.0f);

    if (static_cast<int>(results.size()) > n)
      results.resize(static_cast<size_t>(n));

    return results;
  }

  KeyResult KeyDetector::detectFromNotes(
      const std::vector<uint8_t> &midiNotes) const
  {
    std::array<float, 12> pcDur{};
    for (auto n : midiNotes)
      pcDur[n % 12] += 1.0f;
    return detect(pcDur);
  }

  KeyResult KeyDetector::detectFromPCS(const PitchClassSet &pcs) const
  {
    std::array<float, 12> pcDur{};
    for (int pc = 0; pc < 12; ++pc)
      if (pcs.has(static_cast<PitchClass>(pc)))
        pcDur[pc] = 1.0f;
    return detect(pcDur);
  }

  KeyResult KeyDetector::detectFromChords(const std::vector<Chord> &chords) const
  {
    std::array<float, 12> pcDur{};
    for (const auto &chord : chords)
    {
      // Weight root, third, fifth based on chord quality
      pcDur[static_cast<int>(chord.root)] += 2.0f;
      {
        bool isMinorQ = (chord.quality == ChordQuality::Minor || chord.quality == ChordQuality::Minor7 || chord.quality == ChordQuality::Diminished || chord.quality == ChordQuality::HalfDiminished7 || chord.quality == ChordQuality::Diminished7);
        pcDur[(static_cast<int>(chord.root) + (isMinorQ ? 3 : 4)) % 12] += 1.0f;
        pcDur[(static_cast<int>(chord.root) + 7) % 12] += 1.0f;
      }
    }
    return detect(pcDur);
  }

  // ---- Modulation tracking -----------------------------------------------

  void KeyDetector::feed(const std::array<float, 12> &windowPCDurations)
  {
    KeyResult kr = detect(windowPCDurations);
    history_.push_back(kr);
    if (static_cast<int>(history_.size()) > kHistoryWindow)
      history_.erase(history_.begin());

    // Use the majority key in the recent window
    currentKey_ = kr;
  }

  bool KeyDetector::hasModulation() const
  {
    if (history_.size() < 4)
      return false;
    // Check if the last two detections differ from the first two
    const KeyResult &early = history_[0];
    const KeyResult &late = history_.back();
    return (early.root != late.root || early.isMinor != late.isMinor) && late.confidence > 0.55f;
  }

  KeyResult KeyDetector::currentKey() const
  {
    return currentKey_;
  }

  void KeyDetector::reset()
  {
    history_.clear();
    currentKey_ = {};
    currentKey_.name = "C major";
  }

  // ---- Helpers -----------------------------------------------------------

  std::string KeyDetector::keyName(PitchClass root, bool isMinor)
  {
    static const char *pitchNames[12] = {
        "C", "C#", "D", "Eb", "E", "F",
        "F#", "G", "Ab", "A", "Bb", "B"};
    std::string name = pitchNames[static_cast<int>(root)];
    name += isMinor ? " minor" : " major";
    return name;
  }

} // namespace samvad
