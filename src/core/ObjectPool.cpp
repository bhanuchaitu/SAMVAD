// ============================================================================
// SAMVAD — ObjectPool.cpp
// Pre-allocated pool — mostly header-only
// ============================================================================
#include "samvad/core/ObjectPool.h"
#include "samvad/common/MusicTypes.h"

namespace samvad
{

  // Explicit instantiation for common types.
  template class ObjectPool<DetectionResult>;
  template class ObjectPool<NoteEvent>;

} // namespace samvad
