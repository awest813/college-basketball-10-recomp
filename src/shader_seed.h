// ncaabb10 - fills a new shader cache with the game's shaders. See shader_seed.cpp.
#pragma once

namespace rex::kernel {
class TitleRuntime;
}

namespace ncaabb10 {

// Call with the title loaded, before its launch opens the cache. Returns whether it added anything,
// in which case the launch compiles it and takes a few seconds longer.
bool SeedShaderCache(rex::kernel::TitleRuntime& title);

}  // namespace ncaabb10
