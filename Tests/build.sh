#!/usr/bin/env bash
# Build the game outside the submission folder, with more warnings than the game's own build.
# usage: Tests/build.sh [Debug|Release|Clang]   The program is then in Tests/Build/<type>/Bin
set -o pipefail
here=$(cd "$(dirname "$0")" && pwd)
type=${1:-Debug}
out="$here/Build/$type"
flags=(-DCMAKE_BUILD_TYPE=Debug)
[ "$type" = Release ] && flags=(-DCMAKE_BUILD_TYPE=Release)
[ "$type" = Clang ] && flags+=(-DCMAKE_CXX_COMPILER=clang++)
mkdir -p "$out"
cmake -S "$here/../GameEngine" -B "$out" "${flags[@]}" -DCMAKE_CXX_FLAGS="-Wextra" > "$out/cmake.log" 2>&1 || { tail -20 "$out/cmake.log"; exit 1; }
cmake --build "$out" -j 16 > "$out/build.log" 2>&1
status=$?
# GLM's own setup file gives one harmless -Wextra message, everything else is shown
grep -E 'warning:|error:|undefined reference|multiple definition' "$out/build.log" | grep -v 'glm/core/setup.hpp' | sort -u
cp "$here"/../GameEngine/Source/Shaders/GLSL/* "$out/Bin/" && rsync -a --delete "$here/../GameEngine/Resources/" "$out/Bin/Resources/"
echo "$type build: exit $status"
exit $status
