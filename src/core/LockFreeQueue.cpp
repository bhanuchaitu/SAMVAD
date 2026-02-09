// ============================================================================
// SAMVAD — LockFreeQueue.cpp
// SPSC ring buffer — mostly header-only; this TU for explicit checks
// ============================================================================
#include "samvad/core/LockFreeQueue.h"
#include "samvad/common/MusicTypes.h"

namespace samvad
{

  // Explicit instantiation for common types to catch compilation errors early.
  template class LockFreeQueue<NoteEvent, 1024>;
  template class LockFreeQueue<DetectionResult, 256>;

} // namespace samvad
