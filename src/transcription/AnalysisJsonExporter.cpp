// ============================================================================
// SAMVAD — AnalysisJsonExporter Implementation (Phase 4 — Data Export)
// Writes structured JSON analysis files using nlohmann/json.
// Output format:
//   { "metadata", "notes", "chord_timeline", "raga_timeline",
//     "gamakas", "structure", "tempo_map" }
// ============================================================================

#include "samvad/transcription/AnalysisJsonExporter.h"

#ifdef SAMVAD_HAS_JSON
#include <nlohmann/json.hpp>
#endif

#include <fstream>
#include <sstream>
#include <iomanip>

namespace samvad::transcription
{

  AnalysisJsonExporter::AnalysisJsonExporter() = default;
  AnalysisJsonExporter::~AnalysisJsonExporter() = default;

  void AnalysisJsonExporter::configure(const JsonExportConfig &config)
  {
    config_ = config;
  }

  // ========================================================================
  // Export to string
  // ========================================================================

  std::string AnalysisJsonExporter::exportToString(
      const FullAnalysisData &data)
  {
#ifdef SAMVAD_HAS_JSON
    using json = nlohmann::json;

    json root;

    // Metadata
    if (config_.includeMetadata)
    {
      root["metadata"] = {
          {"source_file", data.sourceFilePath},
          {"duration_sec", data.durationSec},
          {"sample_rate", data.sampleRate},
          {"estimated_key", data.estimatedKey},
          {"avg_bpm", data.avgBpm},
          {"top_raga", data.topRagaName},
          {"top_raga_confidence", data.topRagaConfidence},
          {"samvad_version", "0.1.0"},
          {"pipeline", "Exact Note Pipeline v1"}};
    }

    // Notes array
    if (config_.includeNotes && !data.notes.empty())
    {
      json notesArr = json::array();
      for (const auto &n : data.notes)
      {
        json noteObj = {
            {"pitch_midi", n.pitchMidi},
            {"start_sec", n.startSec},
            {"end_sec", n.endSec},
            {"duration_sec", n.durationSec},
            {"velocity", n.velocity},
            {"confidence", n.confidence},
            {"pitch_bend_cents", n.pitchBendCents}};
        notesArr.push_back(noteObj);
      }
      root["notes"] = notesArr;
    }

    // Microtonal notes
    if (config_.includeNotes && !data.microtonalNotes.empty())
    {
      json mtArr = json::array();
      for (const auto &mn : data.microtonalNotes)
      {
        json obj = {
            {"pitch_midi", mn.pitchMidi},
            {"start_sec", mn.startSec},
            {"end_sec", mn.endSec},
            {"velocity", mn.velocity},
            {"swara", swaraName(mn.swara)},
            {"shruti", mn.shrutiName},
            {"cents_from_sa", mn.centsFromSa},
            {"pitch_bend_cents", mn.pitchBendCents},
            {"gamaka_type", gamakaTypeName(mn.gamakaType)},
            {"gamaka_intensity", mn.gamakaIntensity}};
        mtArr.push_back(obj);
      }
      root["microtonal_notes"] = mtArr;
    }

    // Chord timeline
    if (config_.includeChordTimeline && !data.chordSlices.empty())
    {
      json chordArr = json::array();
      for (const auto &cs : data.chordSlices)
      {
        json obj = {
            {"start_sec", cs.startSec},
            {"end_sec", cs.endSec},
            {"chord", cs.chord.name()},
            {"confidence", cs.confidence},
            {"root", pitchClassName(cs.chord.root)},
            {"quality", chordQualityName(cs.chord.quality)}};

        // Western brain
        json westernBrain = {
            {"chord", cs.chord.name()},
            {"confidence", cs.confidence}};
        obj["western_brain"] = westernBrain;

        chordArr.push_back(obj);
      }
      root["chord_timeline"] = chordArr;
    }

    // Raga timeline
    if (config_.includeRagaTimeline && !data.ragaTimeline.empty())
    {
      json ragaArr = json::array();
      for (const auto &rs : data.ragaTimeline)
      {
        json obj = {
            {"start_sec", rs.startSec},
            {"end_sec", rs.endSec},
            {"raga_id", rs.ragaId},
            {"raga_name", rs.ragaName},
            {"thaat", rs.thaat},
            {"confidence", rs.confidence}};

        // Indian brain
        json indianBrain = {
            {"raga", rs.ragaName},
            {"confidence", rs.confidence},
            {"thaat", rs.thaat}};
        obj["indian_brain"] = indianBrain;

        ragaArr.push_back(obj);
      }
      root["raga_timeline"] = ragaArr;
    }

    // Gamakas
    if (config_.includeGamakas && !data.gamakas.empty())
    {
      json gamakaArr = json::array();
      for (const auto &g : data.gamakas)
      {
        json obj = {
            {"type", gamakaTypeName(g.type)},
            {"base_swara", swaraName(g.baseSwara)},
            {"target_swara", swaraName(g.targetSwara)},
            {"intensity", g.intensity},
            {"deviation_cents", g.deviationCents},
            {"start_time", g.startTime},
            {"duration", g.duration}};
        gamakaArr.push_back(obj);
      }
      root["gamakas"] = gamakaArr;
    }

    // Structural analysis
    if (config_.includeStructure && !data.structure.empty())
    {
      json structArr = json::array();
      for (const auto &seg : data.structure)
      {
        json obj = {
            {"start_sec", seg.startSec},
            {"end_sec", seg.endSec},
            {"label", seg.labelStr},
            {"energy_mean", seg.energyMean},
            {"novelty_score", seg.noveltyScore}};
        structArr.push_back(obj);
      }
      root["structure"] = structArr;
      root["form"] = data.form;
    }

    // Tempo map
    if (config_.includeTempoMap && !data.tempoMap.empty())
    {
      json tempoArr = json::array();
      for (const auto &te : data.tempoMap)
      {
        json obj = {
            {"time_sec", te.timeSec},
            {"bpm", te.bpm}};
        tempoArr.push_back(obj);
      }
      root["tempo_map"] = tempoArr;
    }

    // Pitch contour (optional, can be large)
    if (config_.includePitchContour && !data.contour.empty())
    {
      json contourArr = json::array();
      for (const auto &pt : data.contour)
      {
        json obj = {
            {"time_sec", pt.timeSec},
            {"frequency_hz", pt.frequencyHz},
            {"confidence", pt.confidence},
            {"cents_from_nearest", pt.centsFromNearest},
            {"nearest_midi", pt.nearestMidi}};
        contourArr.push_back(obj);
      }
      root["pitch_contour"] = contourArr;
    }

    // Serialize
    if (config_.prettyPrint)
      return root.dump(config_.indent);
    else
      return root.dump();

#else
    // No JSON library — output minimal text
    std::ostringstream oss;
    oss << "{ \"error\": \"JSON export requires nlohmann/json "
        << "(compile with SAMVAD_HAS_JSON=1)\" }";
    return oss.str();
#endif
  }

  // ========================================================================
  // Export to file
  // ========================================================================

  bool AnalysisJsonExporter::exportToFile(
      const std::string &outputPath,
      const FullAnalysisData &data)
  {
    try
    {
      std::string jsonStr = exportToString(data);

      std::ofstream ofs(outputPath);
      if (!ofs.is_open())
      {
        lastError_ = "Could not open file for writing: " + outputPath;
        return false;
      }

      ofs << jsonStr;
      ofs.close();
      return true;
    }
    catch (const std::exception &e)
    {
      lastError_ = std::string("JSON export failed: ") + e.what();
      return false;
    }
  }

} // namespace samvad::transcription
