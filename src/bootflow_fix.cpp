// ncaabb10 - the "LOADING" box that never goes away.
//
// After the title screen the game plays a shootaround while it loads the front end in the
// background. sub_828AD200 is the bootflow UI's message handler (this = r3, message = r4):
//   12  shows the overlay box with TXT_LOADING1 and sets this+29 ("overlay up"). Sent when the
//       shootaround starts, if the front end load (started earlier) is still flagged as running.
//   13  the load is done: if this+29 is set it clears it and either removes the box or changes it
//       to TXT_PRESS_START_FOR_GAME_MENU, then sends PostBootflowLoadComplete. If this+29 is not
//       set it does nothing at all.
// Message 13 comes from the load-complete state (sub_829123E0), message 12 from another thread's
// flow (sub_8296B338 mode 4), and nothing orders them. On the console the front end load always
// lost the race; here it can win, for instance when a button is pressed on the "Loading team and
// player data" screen or when the game runs slowly with heavy logging. Then 13 finds no box and is
// dropped, 12 puts the box up afterwards, and it reads LOADING on every screen until the game is
// closed (the menus work: only the box is wrong).
//
// The hook remembers a 13 that found no box and, when 12 then puts the box up, sends 13 again, so
// the handler sees the order it was written for. Message 7 (BootflowEnd, sent as the front end
// load starts) forgets a remembered 13, so one load's completion never ends another's box.
// NCAABB10_BOOTFLOW_FIX=0 turns this off.

#include <atomic>
#include <cstdint>
#include <cstdlib>
#include <cstring>

#include <rex/logging/log_category.h>
#include <rex/ppc/hook.h>

REX_EXTERN(__imp__sub_828AD200);

namespace {

constexpr uint32_t kShowLoading = 12;
constexpr uint32_t kLoadComplete = 13;
constexpr uint32_t kBootflowEnd = 7;
constexpr uint32_t kOverlayUpOffset = 29;

bool Enabled() {
  static const bool enabled = [] {
    const char* value = std::getenv("NCAABB10_BOOTFLOW_FIX");
    return !(value && std::strcmp(value, "0") == 0);
  }();
  return enabled;
}

// The handler object whose load-complete message found no box, or 0.
std::atomic<uint32_t> missed_complete{0};

void CallHandler(PPCContext& ctx, uint8_t* base, uint32_t self, uint32_t message) {
  ctx.r3.u64 = self;
  ctx.r4.u64 = message;
  __imp__sub_828AD200(ctx, base);
}

}  // namespace

REX_HOOK_RAW(sub_828AD200) {
  if (!Enabled()) {
    __imp__sub_828AD200(ctx, base);
    return;
  }
  const uint32_t self = ctx.r3.u32;
  const uint32_t message = ctx.r4.u32;
  if (message == kBootflowEnd) {
    missed_complete.store(0, std::memory_order_relaxed);
  } else if (message == kLoadComplete) {
    const bool box_up = base[self + kOverlayUpOffset] != 0;
    REXLOG_INFO("ncaabb10: bootflow load complete, loading box {}", box_up ? "up" : "not up yet");
    missed_complete.store(box_up ? 0 : self, std::memory_order_relaxed);
  }
  __imp__sub_828AD200(ctx, base);
  if (message == kShowLoading) {
    const bool box_up = base[self + kOverlayUpOffset] != 0;
    const bool replay = box_up && missed_complete.load(std::memory_order_relaxed) == self;
    REXLOG_INFO("ncaabb10: bootflow loading box shown{}",
                replay ? " after the load completed: sending load complete again" : "");
    if (replay) {
      missed_complete.store(0, std::memory_order_relaxed);
      CallHandler(ctx, base, self, kLoadComplete);
    }
  }
}
