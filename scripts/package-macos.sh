#!/bin/bash
# Run from the qmake build directory while the matching VLC disk image is mounted.
set -euo pipefail
: "${CPU:?Set CPU to arm64 or x86_64}" "${VLC_ROOT:?Set VLC_ROOT}"
app=SpyderPlayer.app
exe="$app/Contents/MacOS/SpyderPlayer"
vlc="$app/Contents/Frameworks/vlc"
test -x "$exe"
test -f "$VLC_ROOT/lib/libvlc.dylib"
mkdir -p "$vlc"
ditto "$VLC_ROOT/lib" "$vlc/lib"
ditto "$VLC_ROOT/plugins" "$vlc/plugins"
# The original module cache describes the unmodified VideoLAN binaries.
rm -f "$vlc/plugins/plugins.dat"
chmod -R u+w "$vlc"

# Resolve VLC references relative to each consuming Mach-O. Keep the library
# aliases from VLC.app so versioned install names continue to work.
python3 - "$exe" "$vlc" <<'PY'
from pathlib import Path
import os, subprocess, sys
exe, root = map(Path, sys.argv[1:])
lib = root / "lib"
modules = [p for p in root.rglob("*.dylib") if not p.is_symlink()]
if not any(p.name == "libavcodec_plugin.dylib" for p in modules):
    sys.exit("VLC avcodec module is missing")
for binary in [exe] + modules:
    args = []
    listing = subprocess.check_output(["otool", "-L", binary], text=True)
    for line in listing.splitlines()[1:]:
        old = line.strip().split(" (compatibility version")[0]
        target = lib / Path(old).name
        if not target.is_file() or target.samefile(binary):
            continue
        new = "@loader_path/" + os.path.relpath(target, binary.parent)
        if old != new:
            args.extend(["-change", old, new])
    if binary == exe:
        paths = subprocess.check_output(["otool", "-l", binary], text=True)
        for block in paths.split("cmd LC_RPATH")[1:]:
            path = block.split("path ", 1)[1].split(" (offset")[0]
            if path.rstrip("/") == os.environ["VLC_ROOT"] + "/lib":
                args += ["-delete_rpath", path]
    if args:
        subprocess.run(["install_name_tool", *args, binary], check=True)
PY

macdeployqt "$app" -no-strip -no-codesign
# Local testing only. A public release needs Developer ID and notarization.
codesign --force --deep --sign - --timestamp=none "$app"
codesign --verify --deep --strict "$app"
test "$(lipo -archs "$exe")" = "$CPU"
otool -L "$exe"
if otool -l "$exe" | grep -F "$VLC_ROOT"; then
    echo "Executable still refers to the build-time VLC volume" >&2
    exit 1
fi
mkdir -p dmg-root
ditto "$app" "dmg-root/$app"
ln -s /Applications dmg-root/Applications
hdiutil create -volname SpyderPlayer -srcfolder dmg-root -format UDZO -ov "SpyderPlayer-$CPU.dmg"
hdiutil verify "SpyderPlayer-$CPU.dmg"
