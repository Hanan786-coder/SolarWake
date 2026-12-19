#!/usr/bin/env bash
set -eo pipefail

# Build with the same toolchain and CMake target as the local web release.
sdk="$(mktemp -d)"
curl -fsSL --retry 3 https://codeload.github.com/emscripten-core/emsdk/tar.gz/7f4280111b8477703938110161e480c85229f710 |
  tar -xz -C "$sdk" --strip-components=1
"$sdk/emsdk" install 7.0.5
"$sdk/emsdk" activate 7.0.5
source "$sdk/emsdk_env.sh"

if ! command -v cmake >/dev/null || ! command -v ninja >/dev/null; then
  python3 -m pip install --target "$sdk/tools" cmake==3.31.6 ninja==1.11.1.4
  export PATH="$sdk/tools/bin:$PATH"
  export PYTHONPATH="$sdk/tools:${PYTHONPATH:-}"
fi
emcmake cmake -S . -B out/build/web -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build out/build/web
