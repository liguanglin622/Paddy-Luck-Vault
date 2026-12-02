#!/usr/bin/env bash
# 接福纳财 · local build helper
# SPDX-License-Identifier: Apache-2.0
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
cd "$ROOT"

if [[ -z "${IDF_PATH:-}" ]]; then
  for cand in "$ROOT/../.tools/esp-idf" "$HOME/esp/esp-idf"; do
    if [[ -f "$cand/export.sh" ]]; then IDF_PATH="$cand"; break; fi
  done
fi
if [[ -z "${IDF_PATH:-}" || ! -f "$IDF_PATH/export.sh" ]]; then
  echo "ESP-IDF not found. Set IDF_PATH first." >&2
  exit 1
fi
IDF_PATH="$(cd "$IDF_PATH" && pwd)"
export IDF_PATH

if [[ -z "${IDF_TOOLS_PATH:-}" ]]; then
  if [[ -d "$ROOT/../.tools/espressif" ]]; then
    IDF_TOOLS_PATH="$ROOT/../.tools/espressif"
  else
    IDF_TOOLS_PATH="$HOME/.espressif"
  fi
fi
if [[ -d "$IDF_TOOLS_PATH" ]]; then
  IDF_TOOLS_PATH="$(cd "$IDF_TOOLS_PATH" && pwd)"
fi
export IDF_TOOLS_PATH

# Prefer an existing ESP-IDF Python env. This avoids export.sh latching onto a
# newer system Python for which the IDF packages were not installed.
PYENV="${IDF_PYTHON_ENV_PATH:-}"
if [[ -z "$PYENV" ]]; then
  for cand in "$IDF_TOOLS_PATH"/python_env/idf5.5_py3.*_env; do
    [[ -x "$cand/bin/python" ]] && PYENV="$cand"
  done
fi
if [[ -z "$PYENV" || ! -x "$PYENV/bin/python" ]]; then
  echo "No working ESP-IDF Python environment found under $IDF_TOOLS_PATH/python_env" >&2
  exit 1
fi
export IDF_PYTHON_ENV_PATH="$PYENV"
if ! eval "$("$PYENV/bin/python" "$IDF_PATH/tools/idf_tools.py" export --format=key-value 2>/dev/null)"; then
  # An unrelated optional tool (e.g. riscv GDB) may be absent. The compiler and
  # ESP-IDF Python env are enough for an ESP32-S3 application build, so add the
  # installed tool bins explicitly instead of refusing to build.
  while IFS= read -r toolbin; do
    export PATH="$toolbin:$PATH"
  done < <(find "$IDF_TOOLS_PATH/tools" -type d -name bin 2>/dev/null)
fi
export PATH="$PYENV/bin:$IDF_PATH/tools:$PATH"
if [[ -z "${ESP_ROM_ELF_DIR:-}" ]]; then
  ROM_ELF="$(find "$IDF_TOOLS_PATH/tools/esp-rom-elfs" -mindepth 1 -maxdepth 1 -type d 2>/dev/null | sort | tail -1 || true)"
  [[ -n "$ROM_ELF" ]] && export ESP_ROM_ELF_DIR="$ROM_ELF"
fi

CMD="${1:-build}"
shift || true
BUILD_DIR="${BUILD_DIR:-build_jie_fu_na_cai}"

case "$CMD" in
  build)
    idf.py -B "$BUILD_DIR" build "$@"
    ;;
  flash)
    idf.py -B "$BUILD_DIR" -p "${PORT:?set PORT=/dev/cu.usbmodem...}" flash "$@"
    ;;
  monitor)
    idf.py -B "$BUILD_DIR" -p "${PORT:?set PORT=/dev/cu.usbmodem...}" monitor "$@"
    ;;
  dev)
    idf.py -B "$BUILD_DIR" -p "${PORT:?set PORT=/dev/cu.usbmodem...}" flash monitor "$@"
    ;;
  *)
    echo "usage: PORT=/dev/cu.usbmodem... $0 [build|flash|monitor|dev]" >&2
    exit 1
    ;;
esac
