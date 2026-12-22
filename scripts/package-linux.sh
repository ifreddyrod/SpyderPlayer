#!/usr/bin/env bash
# Build an x86_64 test AppImage from the existing Linux release build.
set -euo pipefail
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
app="$work/SpyderPlayer.AppDir"
out="$PWD/SpyderPlayer-x86_64.AppImage"
qt=$(qmake -query QT_INSTALL_PLUGINS)
qtlib=$(qmake -query QT_INSTALL_LIBS)
vlc=$(pkg-config --variable=libdir libvlc)/vlc
mkdir -p "$app/usr/"{bin,lib/vlc,plugins/platforms,share}
install -m755 build/SpyderPlayer "$app/usr/bin/"
cp assets/icons/spider-dark-icon.png "$app/SpyderPlayer.png"
ln -s SpyderPlayer.png "$app/.DirIcon"
cat >"$app/SpyderPlayer.desktop" <<'EOF'
[Desktop Entry]
Type=Application
Name=SpyderPlayer
Exec=SpyderPlayer
Icon=SpyderPlayer
Terminal=false
Categories=AudioVideo;Player;
EOF
cat >"$app/usr/bin/qt.conf" <<'EOF'
[Paths]
Prefix=..
Plugins=plugins
Libraries=lib
EOF
cat >"$app/AppRun" <<'EOF'
#!/bin/sh
set -eu
root=$(dirname "$(readlink -f "$0")")/usr
export LD_LIBRARY_PATH="$root/lib"
export QT_PLUGIN_PATH="$root/plugins"
export QT_QPA_PLATFORM_PLUGIN_PATH="$root/plugins/platforms"
export VLC_PLUGIN_PATH="$root/lib/vlc/plugins"
export VLC_DATA_PATH="$root/share/vlc"
exec "$root/bin/SpyderPlayer" "$@"
EOF
chmod +x "$app/AppRun"
cp "$qt/platforms/libqxcb.so" "$app/usr/plugins/platforms/"
for group in imageformats iconengines tls networkinformation multimedia xcbglintegrations; do
  if [[ -d "$qt/$group" ]]; then cp -a "$qt/$group" "$app/usr/plugins/"; fi
done
# Use Qt's FFmpeg backend. GStreamer requires a separate system plugin installation.
rm -f "$app/usr/plugins/multimedia/libgstreamermediaplugin.so"
test -f "$app/usr/plugins/multimedia/libffmpegmediaplugin.so"
cp -a "$vlc/plugins" "$app/usr/lib/vlc/"
rm -f "$app/usr/lib/vlc/plugins/plugins.dat"
cp -a /usr/share/vlc "$app/usr/share/"
test -f "$app/usr/lib/vlc/plugins/codec/libavcodec_plugin.so"
for pkg in libvlc5 libvlccore9 vlc-plugin-base vlc-plugin-video-output; do
  install -Dm644 "/usr/share/doc/$pkg/copyright" "$app/usr/share/doc/$pkg/copyright"
done

# Include dependencies of dynamically loaded modules as well as the executable.
# Keep glibc, the display driver and the host graphics dispatch stack on the host.
python3 - "$app/usr" "$qtlib" "$vlc" <<'PY'
import os, re, shutil, subprocess, sys
from pathlib import Path
root = Path(sys.argv[1])
env = dict(os.environ, LC_ALL="C", LD_LIBRARY_PATH=":".join(sys.argv[2:]))
host = re.compile(r"lib(c|m|mvec|rt|dl|pthread|resolv|anl|util|nss_.*|GL|GLX|GLdispatch|OpenGL|EGL|GLESv[12]|drm|gbm|vulkan|cuda|nvidia.*)\.so\.")
files = [root/"bin/SpyderPlayer", *root.rglob("*.so")]
deps = {}
for binary in files:
    lines = subprocess.check_output(["ldd", binary], text=True, env=env)
    for line in lines.splitlines():
        if "=> not found" in line:
            sys.exit(f"{binary}: {line}")
        match = re.match(r"\s*(\S+) => (/\S+) \(", line)
        if not match:
            continue
        name, path = match.groups()
        if host.match(name):
            continue
        deps.setdefault(name, path)
for name, path in deps.items():
    shutil.copy2(path, root/"lib"/name)
print(f"Staged {len(deps)} dependencies for {len(files)} ELF files")
PY

# Fetch the official AppImage builder and runtime with release asset verification.
get_asset() {
  local repo=$1 asset=$2 dest=$3 meta digest
  meta=$(curl --retry 3 -fsSL "https://api.github.com/repos/AppImage/$repo/releases/tags/continuous")
  digest=$(jq -er --arg name "$asset" '.assets[] | select(.name==$name) | .digest' <<<"$meta")
  [[ "$digest" =~ ^sha256:[a-f0-9]{64}$ ]]
  curl --retry 3 -fsSL "https://github.com/AppImage/$repo/releases/download/continuous/$asset" -o "$dest"
  printf '%s  %s\n' "${digest#sha256:}" "$dest" | sha256sum -c -
}
get_asset appimagetool appimagetool-x86_64.AppImage "$work/tool"
get_asset type2-runtime runtime-x86_64 "$work/runtime"
chmod +x "$work/tool"
ARCH=x86_64 "$work/tool" --appimage-extract-and-run --runtime-file "$work/runtime" "$app" "$out"
chmod +x "$out"

# Exercise the final image without FUSE or the Qt installation on PATH.
cd "$work"
"$out" --appimage-extract >/dev/null
unset QT_PLUGIN_PATH QT_QPA_PLATFORM_PLUGIN_PATH QTDIR QT_ROOT_DIR LD_LIBRARY_PATH VLC_PLUGIN_PATH
export PATH=/usr/bin:/bin
export XDG_CONFIG_HOME="$work/config" XDG_DATA_HOME="$work/data" XDG_CACHE_HOME="$work/cache"
root="$work/squashfs-root/usr"
LD_LIBRARY_PATH="$root/lib" VLC_PLUGIN_PATH="$root/lib/vlc/plugins" python3 - "$root" <<'PY'
import ctypes as c, sys
from pathlib import Path
root = Path(sys.argv[1])
c.CDLL(str(root/"plugins/multimedia/libffmpegmediaplugin.so"))
vlc = c.CDLL(str(root/"lib/libvlc.so.5"))
vlc.libvlc_new.argtypes = [c.c_int, c.POINTER(c.c_char_p)]
vlc.libvlc_new.restype = c.c_void_p
vlc.libvlc_release.argtypes = [c.c_void_p]
vlc.libvlc_release.restype = None
args = (c.c_char_p*2)(b"--avcodec-hw=any", b"--no-plugins-cache")
instance = vlc.libvlc_new(len(args), args)
if not instance:
    sys.exit("Bundled libVLC initialization failed")
vlc.libvlc_release(instance)
PY
export QT_QPA_PLATFORM=xcb
xvfb-run -a bash -eu <<'EOF'
./squashfs-root/AppRun >startup.log 2>&1 &
pid=$!
trap 'cat startup.log; kill "$pid" 2>/dev/null || true' EXIT
sleep 12
kill -0 "$pid"
for lib in libQt6Core libvlc.so libvlccore libqxcb; do
  grep -F "/squashfs-root/usr/" "/proc/$pid/maps" | grep -F "$lib" >/dev/null
done
if grep -Ei 'Failed to create VLC|VLC initialization error|could not load the Qt platform' startup.log; then exit 1; fi
echo "SpyderPlayer started with bundled Qt, XCB and VLC."
EOF
