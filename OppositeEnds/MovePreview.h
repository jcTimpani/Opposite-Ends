#pragma once

#include "ObstacleSystem.h"

#include <vector>

// Uses the real movement rules on a COPY of the board so hint ghosts follow
// ice, gates and crate pushes without spending moves or changing Undo history.
class MovePreview {
public:
    using Position = ObstacleSystem::Position;
    struct Result {
        bool validInput = false;
        bool accepted = false;
        bool wouldWin = false;
        bool wouldLose = false;
        Position primary{0, 0};
        Position opposite{0, 0};
        std::vector<Position> movedCrates;
        // The original cells vacated by a pushed crate, for source/destination highlighting.
        std::vector<Position> movedCrateSources;
    };

    static Result Simulate(const ObstacleSystem& board, char direction);
};
