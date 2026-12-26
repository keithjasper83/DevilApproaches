#!/bin/bash
set -euo pipefail

INCLUDES="-I. -Itests/mocks"
CXXFLAGS="-std=c++17"

run_test() {
    local name="$1"
    shift
    g++ $CXXFLAGS -o "/tmp/$name" "$@" $INCLUDES
    "/tmp/$name"
    rm -f "/tmp/$name"
}

run_test test_player tests/test_player.cpp Player.cpp Level.cpp Room.cpp Unit.cpp Economy.cpp Projectile.cpp
run_test test_map tests/test_map.cpp Level.cpp Room.cpp Unit.cpp Projectile.cpp
run_test test_economy tests/test_economy.cpp Economy.cpp
run_test test_unit tests/test_unit.cpp Unit.cpp
run_test test_combat tests/test_combat.cpp Unit.cpp Level.cpp Room.cpp Projectile.cpp
run_test test_ai tests/test_ai.cpp AIPlayer.cpp Level.cpp Room.cpp Economy.cpp Unit.cpp Projectile.cpp
