#!/usr/bin/env bash
set -euo pipefail

# Fetches the 7 upstream MIT/Apache-2.0/Zlib third_party C++ libraries at exact verified commits.
# (The 5 single-header libraries cgltf, stb, vma, entt, miniaudio are already vendored in third_party/.)

REPO="$(cd "$(dirname "$0")/.." && pwd)"
TP="$REPO/third_party"
mkdir -p "$TP"

clone_pinned() {
  local dir="$1"
  local url="$2"
  local ref="$3"
  if [ -d "$TP/$dir/.git" ] || [ -f "$TP/$dir/CMakeLists.txt" ] || [ -f "$TP/$dir/imgui.h" ]; then
    echo "[SKIP] third_party/$dir already present"
    return
  fi
  echo "[FETCH] $dir ($ref) from $url"
  git clone --depth 1 --branch "$ref" "$url" "$TP/$dir" 2>/dev/null || {
    git clone "$url" "$TP/$dir"
    git -C "$TP/$dir" checkout "$ref"
  }
}

clone_pinned jolt             https://github.com/jrouwe/JoltPhysics.git             v5.2.0
clone_pinned ozz-animation    https://github.com/guillaumeblanc/ozz-animation.git   0.17.0
clone_pinned astc-encoder     https://github.com/ARM-software/astc-encoder.git      5.1.0
clone_pinned meshoptimizer    https://github.com/zeux/meshoptimizer.git             v0.22
clone_pinned recastnavigation https://github.com/recastnavigation/recastnavigation.git v1.6.0
clone_pinned imgui            https://github.com/ocornut/imgui.git                  v1.91.8
clone_pinned luau             https://github.com/luau-lang/luau.git                 d991dad

echo "All 7 upstream third_party repositories are ready in $TP"
