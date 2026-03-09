// ============================================================================
// SAMVAD — VoiceLeading.cpp  (Phase 2)
// ============================================================================
#include "samvad/western/VoiceLeading.h"
#include <algorithm>
#include <cmath>
#include <sstream>
#include <numeric>

namespace samvad
{

  VoiceLeading::VoiceLeading() = default;

  void VoiceLeading::setPreferContrary(bool prefer) { preferContrary_ = prefer; }
  void VoiceLeading::setMaxLeapSemitones(int max) { maxLeap_ = std::max(1, max); }

  // ---- Static helpers ---------------------------------------------------

  bool VoiceLeading::hasParallel5ths(
      const std::array<uint8_t, 4> &c1,
      const std::array<uint8_t, 4> &c2)
  {
    // Check all voice pairs
    for (int i = 0; i < 4; ++i)
      for (int j = i + 1; j < 4; ++j)
      {
        int interval1 = std::abs(static_cast<int>(c1[i]) - static_cast<int>(c1[j])) % 12;
        int interval2 = std::abs(static_cast<int>(c2[i]) - static_cast<int>(c2[j])) % 12;
        if (interval1 == 7 && interval2 == 7) // Perfect 5th
        {
          // Both voices must move (not oblique)
          if (c1[i] != c2[i] || c1[j] != c2[j])
            return true;
        }
      }
    return false;
  }

  bool VoiceLeading::hasParallel8ths(
      const std::array<uint8_t, 4> &c1,
      const std::array<uint8_t, 4> &c2)
  {
    for (int i = 0; i < 4; ++i)
      for (int j = i + 1; j < 4; ++j)
      {
        int interval1 = std::abs(static_cast<int>(c1[i]) - static_cast<int>(c1[j])) % 12;
        int interval2 = std::abs(static_cast<int>(c2[i]) - static_cast<int>(c2[j])) % 12;
        if (interval1 == 0 && interval2 == 0) // Unison/octave
        {
          if (c1[i] != c2[i] || c1[j] != c2[j])
            return true;
        }
      }
    return false;
  }

  // ---- Primary analysis -------------------------------------------------

  VoiceLeadingResult VoiceLeading::analyze(
      const std::array<uint8_t, 4> &chord1,
      const std::array<uint8_t, 4> &chord2) const
  {
    VoiceLeadingResult result;

    result.hasParallel5ths = hasParallel5ths(chord1, chord2);
    result.hasParallel8ths = hasParallel8ths(chord1, chord2);

    // Compute voice motions
    int bassMotion = static_cast<int>(chord2[0]) - static_cast<int>(chord1[0]);
    result.totalMotion = 0;

    for (int v = 0; v < 4; ++v)
    {
      VoiceMotion vm;
      vm.semitones = static_cast<int>(chord2[v]) - static_cast<int>(chord1[v]);
      vm.parallel5th = false;
      vm.parallel8th = false;

      // Contrary if this voice moves opposite to the bass
      if (v > 0)
        vm.contrary = (vm.semitones > 0) != (bassMotion > 0);
      else
        vm.contrary = false;

      result.totalMotion += std::abs(vm.semitones);
      result.voiceMotions.push_back(vm);
    }

    // Anti-parallel if outer voices move to same interval in contrary motion
    if (result.voiceMotions.size() == 4)
    {
      int soprano = result.voiceMotions[3].semitones;
      int bass = result.voiceMotions[0].semitones;
      if ((soprano > 0) != (bass > 0) && bass != 0 && soprano != 0)
        result.hasAntiParallel = true;
    }

    result.rating = computeRating(result);

    // Quality label
    if (result.rating >= 0.80f)
      result.quality = VoiceLeadingQuality::Excellent;
    else if (result.rating >= 0.60f)
      result.quality = VoiceLeadingQuality::Good;
    else if (result.rating >= 0.40f)
      result.quality = VoiceLeadingQuality::Fair;
    else
      result.quality = VoiceLeadingQuality::Poor;

    // Build description
    std::ostringstream oss;
    oss << "Total motion: " << result.totalMotion << " semitones";
    if (result.hasParallel5ths)
      oss << ", parallel 5ths!";
    if (result.hasParallel8ths)
      oss << ", parallel 8ths!";
    if (result.hasAntiParallel)
      oss << ", anti-parallel outer voices";

    static const char *qualNames[] = {"Excellent", "Good", "Fair", "Poor"};
    oss << " [" << qualNames[static_cast<int>(result.quality)] << "]";
    result.description = oss.str();

    return result;
  }

  VoiceLeadingResult VoiceLeading::analyzeChords(
      const Chord &from, const Chord &to) const
  {
    // Build approximate 4-voice spacing from chord tones
    // Place voices in closed position over C4 (60)
    auto buildFourVoices = [](const Chord &chord) -> std::array<uint8_t, 4>
    {
      std::array<uint8_t, 4> voices{};
      // Build voices from chord root and quality (approximate intervals)
      int r = 60 + static_cast<int>(chord.root);
      bool isMinorV = (chord.quality == ChordQuality::Minor || chord.quality == ChordQuality::Minor7 || chord.quality == ChordQuality::Diminished || chord.quality == ChordQuality::HalfDiminished7 || chord.quality == ChordQuality::Diminished7);
      voices[0] = static_cast<uint8_t>(r);
      voices[1] = static_cast<uint8_t>(r + (isMinorV ? 3 : 4));
      voices[2] = static_cast<uint8_t>(r + 7);
      voices[3] = static_cast<uint8_t>(r + 12); // octave-doubled root
      std::sort(voices.begin(), voices.end());
      return voices;
    };

    return analyze(buildFourVoices(from), buildFourVoices(to));
  }

  // ---- Rating computation -----------------------------------------------

  float VoiceLeading::computeRating(const VoiceLeadingResult &r) const
  {
    float score = 1.0f;

    // Penalty for parallel 5ths / 8ths
    if (r.hasParallel5ths)
      score -= 0.35f;
    if (r.hasParallel8ths)
      score -= 0.35f;

    // Penalty for large leaps
    for (const auto &vm : r.voiceMotions)
      if (std::abs(vm.semitones) > maxLeap_)
        score -= 0.1f;

    // Bonus for contrary motion
    if (preferContrary_)
    {
      int contraryCount = 0;
      for (const auto &vm : r.voiceMotions)
        if (vm.contrary)
          ++contraryCount;
      score += static_cast<float>(contraryCount) * 0.05f;
    }

    // Bonus for smooth total motion (< 6 semitones total is ideal for 4 voices)
    if (r.totalMotion <= 6)
      score += 0.10f;
    else if (r.totalMotion > 16)
      score -= 0.15f;

    return std::clamp(score, 0.0f, 1.0f);
  }

} // namespace samvad
