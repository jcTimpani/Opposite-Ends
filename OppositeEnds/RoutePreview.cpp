#include "RoutePreview.h"

#include <algorithm>
#include <utility>

RoutePreview::Result RoutePreview::Predict(const ObstacleSystem& board,
    const std::string& directions, std::size_t maxSteps) {
    Result result;
    if (board.Width() == 0 || board.IsWon() || board.IsLost()) return result;
    // Never allow unbounded previews through calls from the UI or tests.
    const std::size_t limit = std::min<std::size_t>(maxSteps, 4);
    const std::size_t count = std::min(limit, directions.size());
    ObstacleSystem predicted = board;
    for (std::size_t i = 0; i < count; ++i) {
        const char direction = directions[i];
        const MovePreview::Result next = MovePreview::Simulate(predicted, direction);
        if (!next.validInput || !next.accepted) {
            result.stoppedEarly = true;
            break;
        }
        int dr = 0, dc = 0;
        switch (direction) {
        case 'W': case 'w': dr = -1; break;
        case 'A': case 'a': dc = -1; break;
        case 'S': case 's': dr = 1; break;
        case 'D': case 'd': dc = 1; break;
        default: result.stoppedEarly = true; return result;
        }
        if (!predicted.TryMove(dr, dc)) {
            result.stoppedEarly = true;
            break;
        }
        Step step;
        step.input = direction;
        step.primary = predicted.PrimaryPosition();
        step.opposite = predicted.OppositePosition();
        step.wouldWin = predicted.IsWon();
        step.wouldLose = predicted.IsLost();
        step.crateSources = next.movedCrateSources;
        step.crateDestinations = next.movedCrates;
        const bool terminal = step.wouldWin || step.wouldLose;
        result.steps.push_back(std::move(step));
        if (terminal) {
            if (i + 1 < directions.size()) result.stoppedEarly = true;
            break;
        }
    }
    result.truncated = result.steps.size() == limit && directions.size() > limit;
    return result;
}
