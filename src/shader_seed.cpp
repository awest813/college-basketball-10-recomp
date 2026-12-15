// ncaabb10 - the first run without shader hitches.
//
// The SDK translates a shader and has the graphics driver compile its pipeline when the game first
// draws with it, and keeps the result for later runs. On a first run that came in the middle of
// things: frames of 0.3 to 1.5 seconds at the first menu, the tip-off and the first plays, with
// objects missing for the frames before.
//
// The SDK compiles everything in its cache files at the start, on every core, so this adds what the
// game is known to draw with to those files before the launch opens them. The shaders come from the
// player's own game files: the effects (.fx2, RefPack compressed) in boot1.big and data1.big, and
// the loaded game image. shader_seed.inc has where each one is, the few words that Direct3D on the
// console fills in when the game runs, and the pipelines (hashes and render states); it has no
// shader code. tools/shader_seed.py makes it.
//
// Everything is checked: a shader that does not match its checksum (another release of the game,
// changed files) is left out with its pipelines, and compiles when it is drawn, as before. Later
// runs find nothing missing and only read the two files.
// NCAABB10_SHADER_SEED=0 turns this off. NCAABB10_IMAGE_DUMP=<file> writes the loaded game image,
// which the tool needs.

#include "shader_seed.h"

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <map>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <unordered_set>
#include <vector>

#include <rex/kernel/guest_memory.h>
#include <rex/kernel/title_paths.h>
#include <rex/kernel/title_runtime.h>
#include <rex/logging/log_category.h>
#include <rex/path_settings.h>
#include <rex/settings_registry.h>

namespace ncaabb10 {
namespace {

namespace fs = std::filesystem;

struct ShaderSeed {
  uint64_t hash;      // The SDK's: XXH3 of the microcode.
  uint32_t checksum;  // FNV-1a of the same, to check what was read.
  uint32_t offset;
  uint16_t dwords;
  int16_t effect;  // In kEffects, or -1 for the game image.
  uint16_t pixel;
  uint16_t first_fill;
  uint16_t fills;
};

struct Fill {
  uint16_t dword;
  uint32_t value;
};

#include "shader_seed.inc"

constexpr uint32_t kImageBase = 0x82000000;
constexpr uint32_t kImageSize = 0x01800000;  // Rounded up; what is not there reads as zeros.
constexpr uint32_t kPage = 0x1000;

using Bytes = std::vector<uint8_t>;

uint32_t LoadBE32(const uint8_t* p) {
  return uint32_t(p[0]) << 24 | uint32_t(p[1]) << 16 | uint32_t(p[2]) << 8 | p[3];
}

// EA's RefPack: literals and copies from what is already unpacked. Empty when the data is not that.
Bytes Unpack(std::span<const uint8_t> in) {
  if (in.size() < 6 || in[0] != 0x10 || in[1] != 0xFB) {
    return {};
  }
  const size_t size = size_t(in[2]) << 16 | size_t(in[3]) << 8 | in[4];
  Bytes out;
  out.reserve(size);
  size_t at = 5;
  while (at + 4 <= in.size() || (at < in.size() && in[at] >= 0xE0)) {
    const uint8_t a = in[at];
    size_t literal, length = 0, back = 0;
    if (a < 0x80) {
      literal = a & 3;
      length = ((a >> 2) & 7) + 3;
      back = (size_t(a & 0x60) << 3) + in[at + 1] + 1;
      at += 2;
    } else if (a < 0xC0) {
      literal = in[at + 1] >> 6;
      length = (a & 0x3F) + 4;
      back = (size_t(in[at + 1] & 0x3F) << 8) + in[at + 2] + 1;
      at += 3;
    } else if (a < 0xE0) {
      literal = a & 3;
      length = (size_t(a & 0xC) << 6) + in[at + 3] + 5;
      back = (size_t(a & 0x10) << 12) + (size_t(in[at + 1]) << 8) + in[at + 2] + 1;
      at += 4;
    } else {
      literal = a < 0xFC ? (size_t(a & 0x1F) << 2) + 4 : a & 3;
      at += 1;
    }
    if (literal > in.size() - at || out.size() + literal + length > size ||
        (length && back > out.size() + literal)) {
      return {};
    }
    out.insert(out.end(), in.begin() + at, in.begin() + at + literal);
    at += literal;
    for (; length; --length) {
      out.push_back(out[out.size() - back]);
    }
    if (a >= 0xFC) {
      break;
    }
  }
  return out.size() == size ? out : Bytes();
}

// A BIG4 archive: names with the offset and size of each file.
class Archive {
 public:
  explicit Archive(const fs::path& path) : file_(path, std::ios::binary) {
    uint8_t head[16];
    if (!Read(0, head) || std::memcmp(head, "BIG4", 4) != 0) {
      return;
    }
    const uint32_t count = LoadBE32(head + 8), size = LoadBE32(head + 12);
    Bytes table(std::min<uint32_t>(size, 16u << 20));
    if (!Read(sizeof(head), table)) {
      return;
    }
    size_t at = 0;
    for (uint32_t i = 0; i < count && at + 9 <= table.size(); ++i) {
      const auto* name = reinterpret_cast<const char*>(table.data() + at + 8);
      const size_t length = strnlen(name, table.size() - at - 8);
      files_[std::string(name, length)] = {LoadBE32(&table[at]), LoadBE32(&table[at + 4])};
      at += 8 + length + 1;
    }
  }

  Bytes Get(const std::string& name) {
    const auto found = files_.find(name);
    if (found == files_.end() || found->second.second > (16u << 20)) {
      return {};
    }
    Bytes packed(found->second.second);
    return Read(found->second.first, packed) ? Unpack(packed) : Bytes();
  }

 private:
  bool Read(uint64_t offset, std::span<uint8_t> out) {
    file_.clear();
    file_.seekg(static_cast<std::streamoff>(offset));
    file_.read(reinterpret_cast<char*>(out.data()), static_cast<std::streamsize>(out.size()));
    return static_cast<size_t>(file_.gcount()) == out.size();
  }

  std::ifstream file_;
  std::map<std::string, std::pair<uint32_t, uint32_t>> files_;
};

// Reads the shaders of the list, each source at most once.
class Source {
 public:
  Source(rex::kernel::TitleRuntime& title, fs::path game_root)
      : title_(title), game_root_(std::move(game_root)) {}

  // The microcode, as the SDK stores it; empty when the game's files do not have it there.
  Bytes Get(const ShaderSeed& shader) {
    Bytes code(size_t(shader.dwords) * 4);
    if (shader.effect < 0) {
      if (!ReadImage(shader.offset, code)) {
        return {};
      }
    } else {
      const Bytes& effect = Effect(shader.effect);
      if (effect.size() < shader.offset + code.size()) {
        return {};
      }
      std::memcpy(code.data(), effect.data() + shader.offset, code.size());
    }
    for (const Fill& fill : std::span(kFills).subspan(shader.first_fill, shader.fills)) {
      std::memcpy(code.data() + size_t(fill.dword) * 4, &fill.value, 4);
    }
    uint32_t checksum = 0x811C9DC5;
    for (const uint8_t byte : code) {
      checksum = (checksum ^ byte) * 0x01000193;
    }
    return checksum == shader.checksum ? code : Bytes();
  }

  bool ReadImage(uint32_t offset, std::span<uint8_t> out) {
    return title_.GetGuestMemory()
        .CopyFrom(kImageBase + offset, std::as_writable_bytes(out))
        .has_value();
  }

 private:
  const Bytes& Effect(int16_t index) {
    auto [entry, added] = effects_.try_emplace(index);
    if (added) {
      const std::string_view name = kEffects[index];
      const size_t bar = name.find('|');
      const std::string archive(name.substr(0, bar));
      entry->second = archives_.try_emplace(archive, game_root_ / archive)
                          .first->second.Get(std::string(name.substr(bar + 1)));
    }
    return entry->second;
  }

  rex::kernel::TitleRuntime& title_;
  fs::path game_root_;
  std::map<std::string, Archive> archives_;
  std::map<int16_t, Bytes> effects_;
};

struct Renderer {
  const char* shader_file;
  const char* pipeline_file;
  std::span<const uint32_t> shader_header, pipeline_header, pipelines;
  size_t record_dwords;
};

// A record starts with its hash, then the vertex shader's hash and variant and the pixel shader's.
uint64_t Load64(const uint32_t* p) {
  uint64_t value;
  std::memcpy(&value, p, sizeof(value));
  return value;
}

std::optional<Bytes> ReadFile(const fs::path& path) {
  std::error_code ec;
  if (!fs::exists(path, ec)) {
    return ec ? std::nullopt : std::optional<Bytes>(Bytes());
  }
  std::ifstream file(path, std::ios::binary);
  if (!file) {
    return std::nullopt;  // Not to be taken for an empty file: in use by another copy of the game.
  }
  Bytes data((std::istreambuf_iterator<char>(file)), {});
  return file.bad() ? std::nullopt : std::optional(std::move(data));
}

void Append(Bytes& out, const void* data, size_t size) {
  const auto* bytes = static_cast<const uint8_t*>(data);
  out.insert(out.end(), bytes, bytes + size);
}

bool AppendFile(const fs::path& path, const Bytes& data) {
  if (data.empty()) {
    return true;
  }
  std::ofstream file(path, std::ios::binary | std::ios::app);
  file.write(reinterpret_cast<const char*>(data.data()), static_cast<std::streamsize>(data.size()));
  file.close();
  return !file.fail();
}

bool Seed(const Renderer& renderer, const fs::path& folder, Source& source) {
  const auto start = std::chrono::steady_clock::now();
  const fs::path shader_path = folder / renderer.shader_file;
  const fs::path pipeline_path = folder / renderer.pipeline_file;
  const std::optional<Bytes> shader_data = ReadFile(shader_path);
  const std::optional<Bytes> pipeline_data = ReadFile(pipeline_path);
  if (!shader_data || !pipeline_data) {
    return false;
  }

  // What is there already. A file of another version is the SDK's to empty as it opens it; the next
  // run adds to that. One cut short, by a crash, loses its last, partial record, as in the SDK.
  const size_t record_bytes = renderer.record_dwords * 4;
  const auto other_version = [](const Bytes& data, std::span<const uint32_t> header) {
    return !data.empty() && (data.size() < header.size_bytes() ||
                             std::memcmp(data.data(), header.data(), header.size_bytes()) != 0);
  };
  if (other_version(*shader_data, renderer.shader_header) ||
      other_version(*pipeline_data, renderer.pipeline_header)) {
    return false;
  }
  std::unordered_set<uint64_t> shaders, pipelines;
  size_t at = renderer.shader_header.size_bytes();
  while (at + 12 <= shader_data->size()) {
    uint64_t hash;
    uint32_t dwords;
    std::memcpy(&hash, shader_data->data() + at, 8);
    std::memcpy(&dwords, shader_data->data() + at + 8, 4);
    const size_t bytes = 12 + size_t(dwords & 0x7FFFFFFF) * 4;
    if (bytes > shader_data->size() - at) {
      break;
    }
    shaders.insert(hash);
    at += bytes;
  }
  const size_t shader_end = std::min(at, shader_data->size());
  at = renderer.pipeline_header.size_bytes();
  for (; at + record_bytes <= pipeline_data->size(); at += record_bytes) {
    uint64_t hash;
    std::memcpy(&hash, pipeline_data->data() + at, 8);
    pipelines.insert(hash);
  }
  const size_t pipeline_end = std::min(at, pipeline_data->size());

  std::map<uint64_t, const ShaderSeed*> known;
  for (const ShaderSeed& shader : kShaders) {
    known[shader.hash] = &shader;
  }
  Bytes new_shaders, new_pipelines;
  if (shader_data->empty()) {
    Append(new_shaders, renderer.shader_header.data(), renderer.shader_header.size_bytes());
  }
  if (pipeline_data->empty()) {
    Append(new_pipelines, renderer.pipeline_header.data(), renderer.pipeline_header.size_bytes());
  }
  std::unordered_set<uint64_t> failed;
  size_t added_shaders = 0, added_pipelines = 0;
  const auto need = [&](uint64_t hash) {
    if (!hash || shaders.contains(hash)) {
      return true;
    }
    const auto seed = known.find(hash);
    const Bytes code =
        seed != known.end() && !failed.contains(hash) ? source.Get(*seed->second) : Bytes();
    if (code.empty()) {
      failed.insert(hash);
      return false;
    }
    const uint32_t word = seed->second->dwords | uint32_t(seed->second->pixel) << 31;
    Append(new_shaders, &hash, 8);
    Append(new_shaders, &word, 4);
    Append(new_shaders, code.data(), code.size());
    shaders.insert(hash);
    ++added_shaders;
    return true;
  };
  for (size_t i = 0; i < renderer.pipelines.size(); i += renderer.record_dwords) {
    const uint32_t* record = &renderer.pipelines[i];
    if (pipelines.contains(Load64(record))) {
      continue;
    }
    const bool vertex = need(Load64(record + 2)), pixel = need(Load64(record + 6));
    if (vertex && pixel) {
      Append(new_pipelines, record, record_bytes);
      ++added_pipelines;
    }
  }
  if (!failed.empty()) {
    REXLOG_WARN("ncaabb10: {} shaders are not where this port knows them in the game's files; they "
                "compile as the game first draws them", failed.size());
  }
  if (!added_shaders && !added_pipelines) {
    return false;
  }
  std::error_code ec;
  fs::create_directories(folder, ec);
  // The shaders first: a pipeline without its shaders is only skipped, but stays in the file.
  const auto trim = [&](const fs::path& path, const Bytes& data, size_t end) {
    if (end < data.size()) {
      fs::resize_file(path, end, ec);
    }
    return !ec;
  };
  ec.clear();
  if (!trim(shader_path, *shader_data, shader_end) || !AppendFile(shader_path, new_shaders) ||
      !trim(pipeline_path, *pipeline_data, pipeline_end) ||
      !AppendFile(pipeline_path, new_pipelines)) {
    REXLOG_WARN("ncaabb10: could not add shaders to the cache in {}", folder.string());
    return false;
  }
  REXLOG_INFO("ncaabb10: added {} shaders and {} pipelines to {} in {} ms", added_shaders,
              added_pipelines, renderer.pipeline_file,
              std::chrono::duration_cast<std::chrono::milliseconds>(
                  std::chrono::steady_clock::now() - start)
                  .count());
  return true;
}

void DumpImage(Source& source, const char* path) {
  std::ofstream file(path, std::ios::binary);
  for (uint32_t offset = 0; offset < kImageSize; offset += kPage) {
    Bytes page(kPage);
    if (!source.ReadImage(offset, page)) {
      std::fill(page.begin(), page.end(), uint8_t(0));
    }
    file.write(reinterpret_cast<const char*>(page.data()), kPage);
  }
  REXLOG_INFO("ncaabb10: wrote the game image to {}", path);
}

}  // namespace

bool SeedShaderCache(rex::kernel::TitleRuntime& title) {
  Source source(title, title.GetTitlePaths().game_root.Get());
  if (const char* dump = std::getenv("NCAABB10_IMAGE_DUMP"); dump && *dump) {
    DumpImage(source, dump);
  }
  const char* setting = std::getenv("NCAABB10_SHADER_SEED");
  const fs::path root = REX_PATHS().cache_root.Get();
  if ((setting && std::strcmp(setting, "0") == 0) || root.empty()) {
    return false;
  }
  if (auto store = rex::GetSettingsRegistry().Find("gpu.xenos.store_shaders");
      store && (*store)->GetText() != "true") {
    return false;
  }
  const fs::path folder = root / "shaders" / "shareable";
  // Both renderers on Windows: it costs a few milliseconds once, and an unused file is harmless.
  bool added = false;
#if defined(_WIN32)
  added |= Seed({"454108C3.xsh", "454108C3.rtv.d3d12.xpso", kD3D12ShaderHeader, kD3D12PipelineHeader,
        kD3D12Pipelines, 18},
       folder, source);
#endif
  added |= Seed({"454108C3.vk.xsh", "454108C3.fbo.vk.xpso", kVulkanShaderHeader, kVulkanPipelineHeader,
        kVulkanPipelines, 17},
       folder, source);
  return added;
}

}  // namespace ncaabb10
