#!/usr/bin/env bash
# An isolated shadow build. No commits or branch switches in the real checkout.
set -euo pipefail
temp=$(mktemp -d)
trap 'rm -rf "$temp"' EXIT
repo="$temp/source tree"
mkdir -p "$repo/scripts" "$temp/build"
cp version.pri "$repo/"
cp scripts/generate-version.pri "$repo/scripts/"
cat >"$repo/probe.pro" <<'EOF'
TEMPLATE = app
CONFIG -= qt app_bundle
CONFIG += console
SOURCES += probe.cpp
include(version.pri)
EOF
cat >"$repo/probe.cpp" <<'EOF'
#include "SpyderVersion.h"
#include <cstdio>
int main() {
    std::printf("%s %d %s %s\n", APP_VERSION, APP_BUILD_NUMBER, APP_GIT_BRANCH, APP_GIT_HASH);
}
EOF
cd "$temp/build"
qmake "$repo/probe.pro"
check() {
    make -j2
    local actual
    actual=$(./probe)
    echo "$actual"
    test "$actual" = "$1"
}
base=$(awk '$1=="VERSION" {print $3}' "$repo/version.pri")
stage=$(awk '$1=="RELEASE_CHANNEL" {print $3}' "$repo/version.pri")
check "$base-dev.0 0 archive unknown"
git -C "$repo" init -q -b main
git -C "$repo" config user.name "Version test"
git -C "$repo" config user.email test@example.invalid
git -C "$repo" add .
git -C "$repo" commit -qm initial
hash() { git -C "$repo" rev-parse --short=10 HEAD; }
official() {
    if [[ $stage == stable ]]; then echo "$base"; else echo "$base-$stage.$1"; fi
}
check "$(official 1) 1 main $(hash)"
git -C "$repo" switch -qc feature/example
git -C "$repo" commit --allow-empty -qm one
git -C "$repo" commit --allow-empty -qm two
check "$base-dev.3 3 feature/example $(hash)"
git -C "$repo" switch -q main
git -C "$repo" merge --no-ff -qm merge feature/example
check "$(official 2) 4 main $(hash)"
before=$(stat -c '%y' SpyderVersion.h probe.o)
sleep 1
check "$(official 2) 4 main $(hash)"
test "$before" = "$(stat -c '%y' SpyderVersion.h probe.o)"
git -C "$repo" checkout -q --detach
check "$base-dev.4 4 detached $(hash)"
