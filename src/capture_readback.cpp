// ncaabb10 - saved replay photos and replay videos that came out as noise.
//
// Instant Replay saves a photo (a JPEG) or a clip (a VP6 video) of what is on the screen. For each
// picture sub_826C6218, at the end of the frame, has the GPU copy it into a capture texture, and
// sub_826C5E40 then locks that texture, reads it with the CPU and hands it to the encoder.
//
// The SDK keeps the GPU's copies on the graphics card: copying them back to the game's memory makes
// the CPU wait for the card, and nothing else in this game reads one. So the encoder got whatever
// the memory held before. The SDK does copy them back with gpu.xenos.readback_resolve = full, which
// this turns on from the moment a picture is asked for until it has been read. The lock waits for
// the GPU, so by then the copy is done.
// NCAABB10_CAPTURE_READBACK=0 turns this off.

#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <string>

#include <rex/logging/log_category.h>
#include <rex/ppc/hook.h>
#include <rex/setting.h>
#include <rex/settings_registry.h>
#include <rex/types.h>

REX_EXTERN(__imp__sub_826C6218);
REX_EXTERN(__imp__sub_826C5E40);
REX_EXTERN(__imp__sub_826C5D40);

namespace {

constexpr uint32_t kCaptureRequested = 0x8318D453;  // A byte, set until sub_826C6218 took the picture.
constexpr char kSetting[] = "gpu.xenos.readback_resolve";

bool Enabled() {
  static const bool enabled = [] {
    const char* value = std::getenv("NCAABB10_CAPTURE_READBACK");
    return !value || std::strcmp(value, "0") != 0;
  }();
  return enabled;
}

// The render thread asks for the copy; the thread that reads the picture ends it.
std::mutex mutex;
bool on = false;
std::string before;  // The setting as it was, with the layer it came from.
rex::SettingLayer before_layer = rex::SettingLayer::kDefault;

void Set(bool enable) {
  std::lock_guard lock(mutex);
  if (on == enable) {
    return;
  }
  auto found = rex::GetSettingsRegistry().Find(kSetting);
  if (!found) {
    return;
  }
  rex::SettingBase& setting = **found;
  if (enable) {
    before = setting.GetText();
    before_layer = setting.GetLayer();
    if (auto set = setting.SetText(rex::SettingLayer::kRuntime, "full"); !set) {
      static std::once_flag once;
      std::call_once(once, [&] {
        REXLOG_WARN("ncaabb10: saved photos and replays will be noise, {} cannot be set: {}",
                    kSetting, set.error().GetDescription());
      });
      return;
    }
  } else {
    // Back to nothing set, so its layer counts as unset again too, or to the player's own value.
    (void)setting.Reset();
    if (before_layer != rex::SettingLayer::kDefault) {
      (void)setting.SetText(before_layer, before);
    }
  }
  on = enable;
}

}  // namespace

// Takes the picture when one was asked for; runs every frame.
REX_HOOK_RAW(sub_826C6218) {
  if (base[kCaptureRequested] != 0 && Enabled()) {
    Set(true);
  }
  __imp__sub_826C6218(ctx, base);
}

// Reads the picture. Returns its pixels, or 0 when none was taken yet (the caller tries again).
REX_HOOK_RAW(sub_826C5E40) {
  __imp__sub_826C5E40(ctx, base);
  if (ctx.r3.u32 != 0) {
    Set(false);
  }
}

// Frees the capture textures, at the end of a photo or a clip or when it is canceled.
REX_HOOK_RAW(sub_826C5D40) {
  __imp__sub_826C5D40(ctx, base);
  Set(false);
}
