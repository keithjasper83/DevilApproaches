#!/usr/bin/env bash
set -euo pipefail

cd "$(dirname "$0")"
build_dir=$(mktemp -d)
trap 'rm -rf -- "$build_dir"' EXIT

compiler=${CXX:-g++}
"$compiler" -I. -o "$build_dir/test_player" tests/test_player.cpp Player.cpp Level.cpp
"$build_dir/test_player"

"$compiler" -I. -o "$build_dir/test_map" tests/test_map.cpp Level.cpp
"$build_dir/test_map"
