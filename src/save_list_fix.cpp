// ncaabb10 - the wrong heading over a list of exactly two saves.
//
// The Load screen's heading is the type of the selected save: "MY DYNASTY" over Dynasty saves. With
// two saves it read "NCAA BASKETBALL 10 PROFILE" instead. The bug is in the game's own menu script
// (saveload/load.big in preloadfe1.big). When the list arrives, updateListDone does
//     row  = mcRowControl.getSelectedIndex();
//     type = m_curFileList[row].groupID;
//     txtFileType.text = ION_SaveLoad.GetSaveGroupName(type).groupName;
// before it fills mcRowControl, so row and type are undefined, and an undefined value reaches the
// game's code as 0, the profile's type. highlightRow then corrects the heading, but only for more
// than two files; one file takes another path. Only the heading is wrong: loading reads the row
// later, when there is one.
//
// GetSaveGroupName with an undefined type now gets the type of the first save in the list, the row
// that is about to be selected.

#include <cstdint>
#include <cstring>

#include <rex/logging/log_category.h>
#include <rex/ppc/hook.h>
#include <rex/types.h>

REX_EXTERN(__imp__sub_829D2150);
REX_EXTERN(__imp__sub_82C16FF8);

namespace {

// The script engine's value stack: how many values are on it, and the array of pointers to them.
constexpr uint32_t kStackCount = 0x832061D8;
constexpr uint32_t kStackValues = kStackCount + 8;
// In a value's word at +4. Without it the value is undefined (sub_82A80050 converts that to 0).
constexpr uint32_t kValueDefined = 0x08000000;

// The save manager's list of found files: sub_82C15A40 turns these into the script's file list.
constexpr uint32_t kManagerData = 12;
constexpr uint32_t kFilesBegin = 44;
constexpr uint32_t kFilesEnd = 48;
constexpr uint32_t kFileSize = 280;
constexpr uint32_t kFileType = 204;

uint32_t Load32(const uint8_t* base, uint32_t address) {
  uint32_t value;
  std::memcpy(&value, base + address, sizeof(value));
  return rex::byte_swap(value);
}

// Set while GetSaveGroupName runs with an undefined type.
thread_local bool undefined_type = false;

}  // namespace

// The script function ION_SaveLoad.GetSaveGroupName(type); type is the top of the value stack.
REX_HOOK_RAW(sub_829D2150) {
  const uint32_t count = Load32(base, kStackCount);
  const uint32_t values = Load32(base, kStackValues);
  const uint32_t value = count && values ? Load32(base, values + 4 * (count - 1)) : 0;
  undefined_type = value && !(Load32(base, value + 4) & kValueDefined);
  __imp__sub_829D2150(ctx, base);
  undefined_type = false;
}

// The save manager's name lookup behind it: r3 = manager, r4 = type, r5 = buffer, r6 = its size.
REX_HOOK_RAW(sub_82C16FF8) {
  if (undefined_type) {
    const uint32_t data = Load32(base, ctx.r3.u32 + kManagerData);
    const uint32_t begin = data ? Load32(base, data + kFilesBegin) : 0;
    const uint32_t end = data ? Load32(base, data + kFilesEnd) : 0;
    if (begin && end >= begin + kFileSize) {
      ctx.r4.u64 = Load32(base, begin + kFileType);
      REXLOG_INFO("ncaabb10: save list heading asked for no type, using the first save's ({})",
                  ctx.r4.u32);
    }
  }
  __imp__sub_82C16FF8(ctx, base);
}
