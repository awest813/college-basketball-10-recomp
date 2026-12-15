// ncaabb10 - a late frame flips at once instead of a vblank later.
//
// The XDK Direct3D present, sub_823E4BB8, takes one packed word in r3: bits 8-11 are the
// presentation interval in vblanks (in play the game asks for 1, in some presentation scenes 2),
// the low byte an "immediate threshold" in percent of a vblank period (the game passes 8). When a
// frame is late (its target vblank has passed), the present flips at once only if less than the
// threshold of the current vblank period has gone by. Otherwise it targets the next vblank, and the
// render thread stalls until then: a frame a little over 16.7 ms became a 33 ms one. On the console
// an immediate flip tears. Here the guest flip only changes which buffer the host shows, and the
// host presents whole frames, so the hook raises the threshold to 100% and a late frame always
// flips at once. Early frames still wait for their target, so the frame rate cap is unchanged.
//
// Late frames are rare in play here: across seven CPU-vs-CPU games without the hook, four 5 s
// windows held frames over 33 ms (about 30 frames in all, up to 39 ms); three games with it had
// none. Frame rate and frame times are otherwise the same. NCAABB10_IMMEDIATE_FLIP=0 keeps the
// game's threshold.
//
// The layout of the word and the idea come from the NCAA BB Forever port (MIT; its
// force_interval.cpp hooks two instructions inside the function, this wraps the whole call). Its
// other switch there, interval 1 for every frame, does nothing for this port: the scenes that ask
// for interval 2 hold 30 fps by another limit as well.

#include <atomic>
#include <cstdint>
#include <cstdlib>
#include <cstring>

#include <rex/logging/log_category.h>
#include <rex/ppc/hook.h>

REX_EXTERN(__imp__sub_823E4BB8);

namespace {

constexpr uint32_t kIntervalShift = 8;
constexpr uint32_t kIntervalMask = 0xF;
constexpr uint32_t kThresholdMask = 0xFF;
constexpr uint32_t kAlways = 100;

bool Enabled() {
  static const bool enabled = [] {
    const char* value = std::getenv("NCAABB10_IMMEDIATE_FLIP");
    return !value || std::strcmp(value, "0") != 0;
  }();
  return enabled;
}

// One bit per (interval, threshold) pair already logged.
std::atomic<uint64_t> g_logged[(kIntervalMask + 1) * (kThresholdMask + 1) / 64];

}  // namespace

REX_HOOK_RAW(sub_823E4BB8) {
  const uint32_t word = ctx.r3.u32;
  const uint32_t interval = (word >> kIntervalShift) & kIntervalMask;
  const uint32_t threshold = word & kThresholdMask;
  const uint32_t pair = (interval << 8) | threshold;
  const uint64_t bit = uint64_t(1) << (pair % 64);
  const bool raise = Enabled() && threshold < kAlways;
  if (!(g_logged[pair / 64].fetch_or(bit, std::memory_order_relaxed) & bit)) {
    REXLOG_INFO("ncaabb10: present interval {} vblank(s), late frames flip at once under {}% of a "
                "vblank{}",
                interval, threshold, raise ? ", raised to 100%" : "");
  }
  if (raise) {
    ctx.r3.u64 = (word & ~kThresholdMask) | kAlways;
  }
  __imp__sub_823E4BB8(ctx, base);
}
