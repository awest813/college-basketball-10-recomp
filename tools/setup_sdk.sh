#!/bin/bash
# Gets and builds everything the game's build needs, beside this project's folder:
#   ../rexglue-sdk-src  the ReXGlue SDK v0.11.0 with its submodules, and patches/*.patch applied
#   ../vulkan-deps      Vulkan-Headers and Vulkan-Loader v1.4.363 and VMA v3.3.0, built into
#                       ../vulkan-deps/prefix-linux (skipped when VULKAN_SDK names a LunarG SDK)
# then builds and installs the SDK (tools/build_sdk.sh). REXGLUE_SDK_SRC puts the SDK elsewhere,
# as for tools/build_sdk.sh. A step already done is skipped, so after a failure fix the cause and
# run it again.
# Usage: setup_sdk.sh [jobs] [release|debug|relwithdebinfo|all]   (as tools/build_sdk.sh)
set -euo pipefail
here="$(cd "$(dirname "$0")" && pwd)"
top="$(cd "$here/../.." && pwd)"
sdk="${REXGLUE_SDK_SRC:-$top/rexglue-sdk-src}"
deps="$top/vulkan-deps"
command -v git >/dev/null || { echo "git was not found: sudo apt install git" >&2; exit 1; }
toolchain="${NCAABB10_TOOLCHAIN:-$HOME/.local/ncaabb10-toolchain}"
if [ -f "$toolchain/env.sh" ]; then . "$toolchain/env.sh"; fi
# The tools first, so a missing one stops this before the downloads.
"$here/check_tools.sh"

if [ ! -f "$sdk/CMakeLists.txt" ]; then
  echo "Cloning the ReXGlue SDK v0.11.0 into $sdk"
  git clone --branch v0.11.0 --recurse-submodules https://github.com/rexglue/rexglue-sdk.git "$sdk"
fi
git -C "$sdk" submodule update --init --recursive
# The patches' combined result is built from v0.11.0 in a scratch index and compared with the
# SDK source as a whole: patches that change the same lines cannot be checked one by one (a second
# run failed on a patch whose lines a later one had changed again). The tree applied is kept in
# .git, so an update that adds or changes patches can start again from v0.11.0 without losing
# anything.
patches=()
for patch in "$here"/../patches/rexglue-sdk-0.11.0-*.patch; do
  patches+=("$(cd "$(dirname "$patch")" && pwd)/$(basename "$patch")")
done
gitdir="$(git -C "$sdk" rev-parse --absolute-git-dir)"
index="$gitdir/ncaabb10-index"
stamp="$gitdir/ncaabb10-patched"
rm -f "$index"
want="$(
  export GIT_INDEX_FILE="$index"
  git -C "$sdk" read-tree v0.11.0
  for patch in "${patches[@]}"; do
    git -C "$sdk" apply --cached "$patch" ||
      { echo "$(basename "$patch") does not apply to v0.11.0." >&2; exit 1; }
  done
  git -C "$sdk" write-tree
)" || { rm -f "$index"; exit 1; }
rm -f "$index"
if git -C "$sdk" diff --quiet "$want" --; then
  echo "The SDK patches are applied already."
else
  if ! git -C "$sdk" diff --quiet v0.11.0 --; then
    if [ -f "$stamp" ] && git -C "$sdk" diff --quiet "$(cat "$stamp")" --; then
      echo "Replacing the SDK patches an earlier run applied with the current ones."
      git -C "$sdk" checkout v0.11.0 -- .
    else
      echo "The SDK source in $sdk is neither v0.11.0 nor v0.11.0 with the patches this" >&2
      echo "script applied (an older set of them, or changes of your own). To start over from" >&2
      echo "v0.11.0, which drops those changes: git -C '$sdk' checkout v0.11.0 -- ." >&2
      echo "Then run this again." >&2
      exit 1
    fi
  fi
  for patch in "${patches[@]}"; do
    git -C "$sdk" apply "$patch"
    echo "Applied: $(basename "$patch")"
  done
fi
echo "$want" > "$stamp"

clone() {  # clone <folder> <url> <tag>: shallow clone of one tag, unless it is there
  if [ -e "$deps/$1/CMakeLists.txt" ] || [ -d "$deps/$1/include" ]; then return 0; fi
  echo "Cloning $1 $3 into $deps/$1"
  git clone --depth 1 --branch "$3" "$2" "$deps/$1"
}
prefix="$deps/prefix-linux"
if [ -z "${VULKAN_SDK:-}" ] && ! { [ -f "$prefix/include/vulkan/vulkan.h" ] \
    && [ -f "$prefix/include/vma/vk_mem_alloc.h" ] && ls "$prefix"/lib*/libvulkan.so >/dev/null 2>&1; }; then
  mkdir -p "$deps"
  clone Vulkan-Headers https://github.com/KhronosGroup/Vulkan-Headers.git v1.4.363
  clone Vulkan-Loader https://github.com/KhronosGroup/Vulkan-Loader.git v1.4.363
  clone VulkanMemoryAllocator https://github.com/GPUOpen-LibrariesAndSDKs/VulkanMemoryAllocator.git v3.3.0
  "$here/build_vulkan_deps.sh"
fi

exec "$here/build_sdk.sh" "$@"
