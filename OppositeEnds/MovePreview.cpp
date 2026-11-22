#include "MovePreview.h"

MovePreview::Result MovePreview::Simulate(const ObstacleSystem& board, char direction) {
    Result result;
    result.primary = board.PrimaryPosition();
    result.opposite = board.OppositePosition();
    int dr = 0;
    int dc = 0;
    switch (direction) {
    case 'W': case 'w': dr = -1; break;
    case 'A': case 'a': dc = -1; break;
    case 'S': case 's': dr = 1; break;
    case 'D': case 'd': dc = 1; break;
    default: return result;
    }
    result.validInput = true;
    ObstacleSystem predicted = board;
    result.accepted = predicted.TryMove(dr, dc);
    if (!result.accepted) return result;
    result.primary = predicted.PrimaryPosition();
    result.opposite = predicted.OppositePosition();
    result.wouldWin = predicted.IsWon();
    result.wouldLose = predicted.IsLost();
    for (int row = 0; row < predicted.Height(); ++row) {
        for (int col = 0; col < predicted.Width(); ++col) {
            const Position pos{ row, col };
            if (predicted.IsCrate(pos) && !board.IsCrate(pos))
                result.movedCrates.push_back(pos);
            if (board.IsCrate(pos) && !predicted.IsCrate(pos))
                result.movedCrateSources.push_back(pos);
        }
    }
    return result;
}
