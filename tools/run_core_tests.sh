#!/bin/bash
set -euo pipefail

CORE_PUB="unreal/DevilApproaches/Source/DevilCore/Public"
CORE_PRIV="unreal/DevilApproaches/Source/DevilCore/Private/Core"
TEST_SRC="unreal/DevilApproaches/Tests/DevilCoreTests.cpp"

# Compile pure DevilCore modules under strict -Wall -Wextra -Werror
for src in WorldGrid Economy RoomGraph Creature RosterUtils EncounterDirector SaveSerializer Pathfinder JobScheduler PenSimulation CampaignSim; do
    g++ -std=c++20 -O2 -Wall -Wextra -Werror -I"$CORE_PUB" -c "$CORE_PRIV/$src.cpp" -o "/tmp/dc_$src.o"
done

# Compile legacy SFML-mock reference classes (warnings suppressed only for legacy mocks)
g++ -std=c++20 -O2 -w -I. -Itests/mocks -c Level.cpp -o /tmp/leg_Level.o
g++ -std=c++20 -O2 -w -I. -Itests/mocks -c Room.cpp -o /tmp/leg_Room.o
g++ -std=c++20 -O2 -w -I. -Itests/mocks -c Unit.cpp -o /tmp/leg_Unit.o
g++ -std=c++20 -O2 -w -I. -Itests/mocks -c Projectile.cpp -o /tmp/leg_Projectile.o

# Compile & run full test suite (DevilCore + legacy equivalence)
g++ -std=c++20 -O2 -Wall -Wextra -Werror -Wno-unused-parameter -I"$CORE_PUB" -I. -Itests/mocks \
    -o /tmp/devilcore_tests \
    "$TEST_SRC" \
    /tmp/dc_*.o /tmp/leg_*.o

/tmp/devilcore_tests
rm -f /tmp/dc_*.o /tmp/leg_*.o /tmp/devilcore_tests
