// ncaabb10 - the black ESPN.com story picture on a first Dynasty load.
//
// The picture is a posed player over a background, which the game draws into a texture once. A
// state at 0x83189C48 runs it: 1 to 3 wait for the player's assets, 4 draws for one frame, 5 (set
// by sub_82299958 after copying the picture to its texture) has sub_8227D8E0 send
// RenderMsgPlayerPoseReady, 6 cleans up.
//
// The SDK compiles pipelines in the background and skips the draws that need one until it is ready.
// Anything drawn every frame is right a frame later, but this picture has only its one frame: with
// no pipelines stored from an earlier run, every draw in it was skipped and it stayed black. Both
// the Direct3D 12 and the Vulkan renderer finish the waiting pipelines at the end of the frame's
// submission, so drawing the picture again is enough.
//
// The hook runs where state 5 would report the picture ready. It sets the state back to 3 for the
// first kRedraws times, and the game draws the picture again before anyone uses it.
// NCAABB10_POSE_REDRAW=0 turns this off.

#include <cstdint>
#include <cstdlib>
#include <cstring>

#include <rex/logging/log_category.h>
#include <rex/ppc/hook.h>
#include <rex/types.h>

REX_EXTERN(__imp__sub_8227D8E0);

namespace {

constexpr uint32_t kPoseState = 0x83189C48;
constexpr uint32_t kAssetsReady = 3;  // sub_8227BDA8 turns on the pose's drawing and goes to 4.
constexpr uint32_t kDraw = 4;
constexpr uint32_t kDrawn = 5;
// One is what the pipelines need; the second is margin.
constexpr int kRedraws = 2;

bool Enabled() {
  static const bool enabled = [] {
    const char* value = std::getenv("NCAABB10_POSE_REDRAW");
    return !value || std::strcmp(value, "0") != 0;
  }();
  return enabled;
}

// Only the render thread runs the hook.
int redraws = 0;

}  // namespace

REX_HOOK_RAW(sub_8227D8E0) {
  uint32_t state;
  std::memcpy(&state, base + kPoseState, sizeof(state));
  state = rex::byte_swap(state);
  if (state == kDrawn && redraws < kRedraws && Enabled()) {
    ++redraws;
    const uint32_t again = rex::byte_swap(kAssetsReady);
    std::memcpy(base + kPoseState, &again, sizeof(again));
    REXLOG_INFO("ncaabb10: posed player picture drawn, drawing it again ({} of {})", redraws,
                kRedraws);
    return;
  }
  if (state != kAssetsReady && state != kDraw && state != kDrawn) {
    redraws = 0;  // The next picture.
  }
  __imp__sub_8227D8E0(ctx, base);
}
