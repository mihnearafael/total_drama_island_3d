#!/usr/bin/env bash
# Build the test program and run it on a hidden screen. usage: Tests/bot.sh [arguments of the bot]
# BUILD=Sanitize Tests/bot.sh ...   uses the build that checks memory
here=$(cd "$(dirname "$0")" && pwd)
type=${BUILD:-Bot}
out="$here/Build/$type"
flags=(-DCMAKE_BUILD_TYPE=RelWithDebInfo)
[ "$type" = Sanitize ] && flags=(-DCMAKE_BUILD_TYPE=Debug -DSANITIZE=ON -DCMAKE_CXX_FLAGS=-O1)
mkdir -p "$out"
if [ -z "$NOBUILD" ]; then
  cmake -S "$here" -B "$out" "${flags[@]}" > "$out/cmake.log" 2>&1 && cmake --build "$out" -j 16 > "$out/build.log" 2>&1 || { grep -E 'error|undefined' "$out/build.log" "$out/cmake.log" | head -20; exit 1; }
  cp "$here"/../GameEngine/Source/Shaders/GLSL/* "$out/" && rsync -a --delete "$here/../GameEngine/Resources/" "$out/Resources/"
fi
# one hidden screen for all runs
if ! xdpyinfo -display :87 > /dev/null 2>&1; then
  Xvfb :87 -screen 0 1920x1200x24 +extension GLX -nolisten tcp > /dev/null 2>&1 &
  for i in $(seq 50); do xdpyinfo -display :87 > /dev/null 2>&1 && break; sleep 0.1; done
fi
env -u WAYLAND_DISPLAY DISPLAY=:87 LIBGL_ALWAYS_SOFTWARE=1 "$out/bot" "$@"
