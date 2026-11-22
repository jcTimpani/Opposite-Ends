#pragma once

#include "MovePreview.h"

#include <cstddef>
#include <string>
#include <vector>

// Provides a short, read-only projection of the real puzzle rules for route
// hints. Each predicted position is the result of a complete mirrored input,
// including ice movement, crate pushes, portal transfers and powered gates.
class RoutePreview {
public:
    using Position = ObstacleSystem::Position;
    struct Step {
        char input = '\0';
        Position primary{0, 0};
        Position opposite{0, 0};
        bool wouldWin = false;
        bool wouldLose = false;
        std::vector<Position> crateSources;
        std::vector<Position> crateDestinations;
    };
    struct Result {
        std::vector<Step> steps;
        bool truncated = false; // Solution is longer than the displayed preview.
        bool stoppedEarly = false; // Invalid or blocked step, or terminal board.
    };

    // Limit to four turns for legibility; never modifies original board or undo.
    static Result Predict(const ObstacleSystem& board,
        const std::string& directions, std::size_t maxSteps = 4);
};
