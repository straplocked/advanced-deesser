#!/usr/bin/env bash
# Captures the documentation images of the running plugin in docs/images.
#
# Runs the real editor + processor (tests/DocShotHost.cpp, target
# AdvancedDeEsserDocShotHost) on a private Xvfb display, feeds it a synthetic
# voice and grabs the screen with ImageMagick `import` (stills) and ffmpeg
# x11grab (GIF).
#
# Usage: tools/capture_screenshots.sh [build-dir] [out-dir]
# Needs: a build with -DADVANCED_DEESSER_BUILD_TESTS=ON (then
#        `cmake --build <build-dir> --target AdvancedDeEsserDocShotHost`),
#        Xvfb, xdotool, ImageMagick and ffmpeg.
set -euo pipefail
cd "$(dirname "$0")/.."
host="${1:-build}/tests/AdvancedDeEsserDocShotHost"
out="${2:-docs/images}"
[ -x "$host" ] || { echo "missing $host (build target AdvancedDeEsserDocShotHost)"; exit 1; }
mkdir -p "$out"
work="$(mktemp -d)"
W=1056 H=680

export DISPLAY=:$((90 + RANDOM % 100)) HOME="$work" DOC_SHOT_SECONDS=60
Xvfb "$DISPLAY" -screen 0 ${W}x${H}x24 -nolisten tcp >/dev/null 2>&1 &
xvfb_pid=$!
host_pid=
trap 'kill $host_pid $xvfb_pid 2>/dev/null || true; rm -rf "$work"' EXIT
sleep 1

start() { printf '%s\n' "$@" > "$work/scene"; "$host" "$work/scene" >/dev/null 2>&1 & host_pid=$!; xdotool mousemove $((W - 1)) $((H - 1)); }
stop() { kill $host_pid; wait $host_pid 2>/dev/null || true; host_pid=; }
shot() { sleep "$2"; import -window root "$out/$1.png"; echo "  $out/$1.png"; }

echo "capturing:"
start range=8
shot plugin-screenshot 9
ffmpeg -loglevel error -y -f x11grab -framerate 10 -video_size ${W}x${H} -t 3 -i "$DISPLAY" \
    -c:v libx264rgb -crf 0 -preset ultrafast "$work/display.mkv"
ffmpeg -loglevel error -y -i "$work/display.mkv" \
    -vf "scale=720:-1:flags=lanczos,split[a][b];[a]palettegen=max_colors=64:stats_mode=diff[p];[b][p]paletteuse=dither=none:diff_mode=rectangle" \
    "$out/de-essing.gif"
echo "  $out/de-essing.gif"
stop

start range=8 compact_mode=1
shot compact-mode 5
convert "$out/compact-mode.png" -crop ${W}x360+0+0 +repage "$out/compact-mode.png"
stop

echo "done"
