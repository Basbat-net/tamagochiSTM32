#!/usr/bin/env bash
# Downloads the FreeRTOS kernel files this project needs into Middlewares/Third_Party/FreeRTOS.
# Usage: tools/fetch_freertos.sh [project_dir]      (default: the folder above tools/)
set -euo pipefail

VERSION="V10.3.1-kernel-only"   # git tag; kernel V10.3.1, must match tskKERNEL_VERSION_NUMBER
PROJECT_DIR="${1:-$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)}"
DEST="$PROJECT_DIR/Middlewares/Third_Party/FreeRTOS"
TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT

echo "Fetching FreeRTOS-Kernel $VERSION ..."
git clone --quiet --depth 1 --branch "$VERSION" https://github.com/FreeRTOS/FreeRTOS-Kernel.git "$TMP/k"

rm -rf "$DEST"
mkdir -p "$DEST/Source/include" "$DEST/Source/portable/GCC/ARM_CM4F" "$DEST/Source/portable/MemMang"
cp "$TMP/k/LICENSE" "$DEST/LICENSE"
cp "$TMP"/k/{event_groups,list,queue,stream_buffer,tasks,timers}.c "$DEST/Source/"
cp "$TMP"/k/include/*.h "$DEST/Source/include/"
cp "$TMP"/k/portable/GCC/ARM_CM4F/{port.c,portmacro.h} "$DEST/Source/portable/GCC/ARM_CM4F/"
cp "$TMP/k/portable/MemMang/heap_4.c" "$DEST/Source/portable/MemMang/"
echo "Done: $DEST"
