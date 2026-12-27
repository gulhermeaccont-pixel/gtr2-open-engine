#!/usr/bin/env bash
# SPDX-License-Identifier: MPL-2.0
# Compiles every file of game/ with the NDK, one by one, and lists those that fail. A measure, not a gate.
set -u
cd "$(dirname "$0")/.."
cc="$(echo "$ANDROID_NDK_HOME"/toolchains/llvm/prebuilt/*/bin/aarch64-linux-android24-clang)"
tmp="$(mktemp -d)"
echo '#define BUILD_ID "android"' > "$tmp/build_id.h"
echo '#define RFV_CATALOG_ID "android"' >> "$tmp/build_id.h"
ok=0 bad=0
for f in game/*.c; do
  if "$cc" -c -w -Werror=implicit-function-declaration -DMB_DOUBLE -DPHYS_DOUBLE -DAI_EVAL_DOUBLE -D_GNU_SOURCE \
      -Igame -I"$tmp" -o "$tmp/o.o" "$f" 2>"$tmp/err"; then ok=$((ok + 1))
  else bad=$((bad + 1)); echo "$f: $(grep -m1 'error' "$tmp/err")"; fi
done
echo "game/: $ok compile, $bad fail"
rm -rf "$tmp"
