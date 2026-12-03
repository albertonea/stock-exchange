#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"

cmake -S . -B build-release -DCMAKE_BUILD_TYPE=Release > /dev/null
cmake --build build-release --target engine > /dev/null
LIB=build-release/libengine.dylib
[[ -f "$LIB" ]] || LIB=build-release/libengine.so

JAVA_VERSION=$(java -XshowSettings:properties -version 2>&1 | awk -F'= ' '/java.specification.version/ {print $2}')
exec java --enable-preview --source "$JAVA_VERSION" --enable-native-access=ALL-UNNAMED \
    -Dengine.lib="$LIB" stress/EngineStressTest.java "$@"
