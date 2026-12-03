#!/bin/sh
# From the Opposite Ends repository root: sh tests/run_portable_tests.sh
set -eu
CXX=${CXX:-clang++}
OUT="${TMPDIR:-/tmp}/opposite_ends_stage4_tests"
VALIDATOR="${TMPDIR:-/tmp}/opposite_ends_validate_levels"
"$CXX" -std=c++14 -O2 -Wall -Wextra -pedantic \
    tests/ObstacleSystemTests.cpp OppositeEnds/ObstacleSystem.cpp \
    OppositeEnds/PuzzleSolver.cpp -o "$OUT"
"$OUT"
"$CXX" -std=c++14 -O2 -Wall -Wextra -pedantic \
    tools/ValidateLevels.cpp OppositeEnds/ObstacleSystem.cpp \
    OppositeEnds/PuzzleSolver.cpp -o "$VALIDATOR"
"$VALIDATOR" Levels/level*.txt

# Persistent move records and deterministic ratings (no Windows dependencies).
SCORES="${TMPDIR:-/tmp}/opposite_ends_progress_tests"
"$CXX" -std=c++14 -O2 -Wall -Wextra -pedantic \
    tests/LevelProgressTests.cpp OppositeEnds/LevelProgress.cpp \
    OppositeEnds/ObstacleSystem.cpp OppositeEnds/PuzzleSolver.cpp -o "$SCORES"
"$SCORES"
RATINGS="${TMPDIR:-/tmp}/opposite_ends_analyze_ratings"
"$CXX" -std=c++14 -O2 -Wall -Wextra -pedantic \
    tools/AnalyzeRatings.cpp OppositeEnds/ObstacleSystem.cpp \
    OppositeEnds/PuzzleSolver.cpp OppositeEnds/LevelProgress.cpp -o "$RATINGS"
"$RATINGS" Levels/level*.txt

# Dual-astronaut line-of-sight and exploration memory (portable C++14).
VISION="${TMPDIR:-/tmp}/opposite_ends_visibility_tests"
"$CXX" -std=c++14 -O2 -Wall -Wextra -pedantic \
    tests/VisibilitySystemTests.cpp OppositeEnds/VisibilitySystem.cpp \
    OppositeEnds/ExplorationMap.cpp OppositeEnds/ObstacleSystem.cpp \
    -o "$VISION"
"$VISION"

# Non-destructive ghost preview using the complete gameplay movement rules.
PREVIEW="${TMPDIR:-/tmp}/opposite_ends_preview_tests"
"$CXX" -std=c++14 -O2 -Wall -Wextra -pedantic \
    tests/MovePreviewTests.cpp OppositeEnds/MovePreview.cpp \
    OppositeEnds/ObstacleSystem.cpp OppositeEnds/PuzzleSolver.cpp -o "$PREVIEW"
"$PREVIEW"

# Short multi-step route forecasting is pure C++14 and never changes live game state.
ROUTE="${TMPDIR:-/tmp}/opposite_ends_route_tests"
"$CXX" -std=c++14 -O2 -Wall -Wextra -pedantic \
    tests/RoutePreviewTests.cpp OppositeEnds/RoutePreview.cpp \
    OppositeEnds/MovePreview.cpp OppositeEnds/ObstacleSystem.cpp \
    OppositeEnds/PuzzleSolver.cpp -o "$ROUTE"
"$ROUTE"

# Full campaign regression: exact hint/route behavior and shortest solutions.
CAMPAIGN="${TMPDIR:-/tmp}/opposite_ends_campaign_tests"
"$CXX" -std=c++14 -O2 -Wall -Wextra -pedantic \
    tests/CampaignTests.cpp OppositeEnds/RoutePreview.cpp \
    OppositeEnds/MovePreview.cpp OppositeEnds/ObstacleSystem.cpp \
    OppositeEnds/PuzzleSolver.cpp -o "$CAMPAIGN"
"$CAMPAIGN"
