#!/usr/bin/env bash
set -euo pipefail

PROJECT_DIR="$(cd "$(dirname "$0")"/.. && pwd)"
BUILD_DIR="$PROJECT_DIR/build-macos"

if [[ ! -d "$BUILD_DIR" ]]; then
  mkdir -p "$BUILD_DIR"
fi

pushd "$BUILD_DIR" >/dev/null

# Configure with Qt5
cmake -G "Unix Makefiles" -DCMAKE_BUILD_TYPE=Debug "$PROJECT_DIR"
cmake --build . -- -j$(sysctl -n hw.ncpu)

APP_PATH="$BUILD_DIR/NexRoom.app"

if [[ -x "$(command -v macdeployqt)" ]]; then
  macdeployqt "$APP_PATH" -verbose=2
fi

echo "Launching: $APP_PATH"
open "$APP_PATH"

popd >/dev/null