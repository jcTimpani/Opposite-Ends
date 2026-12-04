// Validate the full campaign with the same solver and route/ghost APIs as Game.cpp.
#include "../OppositeEnds/ObstacleSystem.h"
#include "../OppositeEnds/PuzzleSolver.h"
#include "../OppositeEnds/RoutePreview.h"
#include "../OppositeEnds/MovePreview.h"
#include <algorithm>
#include <cassert>
#include <iomanip>
#include <iostream>
#include <sstream>

static bool Same(ObstacleSystem::Position a, ObstacleSystem::Position b) {
    return a.row == b.row && a.col == b.col;
}
static bool Move(ObstacleSystem& board, char input) {
    switch (input) {
    case 'W': return board.TryMove(-1, 0);
    case 'A': return board.TryMove(0, -1);
    case 'S': return board.TryMove(1, 0);
    case 'D': return board.TryMove(0, 1);
    default: return false;
    }
}
int main() {
    int previousPar = 0;
    for (int level = 1; level <= 15; ++level) {
        std::ostringstream path;
        path << "Levels/level" << std::setfill('0') << std::setw(2) << level << ".txt";
        ObstacleSystem board;
        assert(board.LoadFromFile(path.str()));
        // Keep gameplay HUD and shortcut panel clear of all campaign boards.
        assert(board.Width() <= 10 && board.Height() <= 11);
        const auto initial = PuzzleSolver::Solve(board); // actual 20,000-state in-game cap
        assert(initial.status == PuzzleSolver::Status::Solved);
        const int par = static_cast<int>(initial.moves.size());
        if (level >= 7) assert(par > previousPar);
        previousPar = par;
        // A wall-only board with unequal sums of start/goal positions cannot
        // be solved entirely with mirrored motion: at least one actor must stop.
        if (level == 7) {
            const auto r = board.PrimaryPosition(), b = board.OppositePosition();
            const auto c = board.PrimaryGoal(), h = board.OppositeGoal();
            assert(r.row + b.row != c.row + h.row || r.col + b.col != c.col + h.col);
            for (int y = 0; y < board.Height(); ++y) for (int x = 0; x < board.Width(); ++x) {
                assert(!board.IsIceTile({y,x}) && !board.IsPortal({y,x}) && !board.IsDoor({y,x}));
            }
            assert(board.CrateCount() == 0);
        }
        int wallStops = 0;
        for (int turn = 0; turn < par; ++turn) {
            const auto solution = PuzzleSolver::Solve(board);
            assert(solution.status == PuzzleSolver::Status::Solved);
            assert(solution.moves.size() == static_cast<std::size_t>(par - turn));
            const auto p = board.PrimaryPosition(), q = board.OppositePosition();
            const int count = board.MoveCount();
            const auto ghost = MovePreview::Simulate(board, solution.moves.front());
            assert(ghost.accepted && !ghost.wouldLose);
            const auto route = RoutePreview::Predict(board, solution.moves);
            assert(route.steps.size() == std::min<std::size_t>(4, solution.moves.size()));
            assert(!route.stoppedEarly);
            assert(Same(p, board.PrimaryPosition()) && Same(q, board.OppositePosition()));
            assert(board.MoveCount() == count);
            ObstacleSystem forecast = board;
            for (const auto& step : route.steps) {
                assert(Move(forecast, step.input));
                assert(Same(forecast.PrimaryPosition(), step.primary));
                assert(Same(forecast.OppositePosition(), step.opposite));
                assert(!forecast.IsLost() && !step.wouldLose);
            }
            const char m = solution.moves.front();
            const int dr = m == 'W' ? -1 : m == 'S' ? 1 : 0;
            const int dc = m == 'A' ? -1 : m == 'D' ? 1 : 0;
            const bool redWall = board.IsWall({p.row + dr, p.col + dc});
            const bool blueWall = board.IsWall({q.row - dr, q.col - dc});
            assert(Move(board, m));
            assert(!board.IsLost());
            assert(Same(board.PrimaryPosition(), ghost.primary));
            assert(Same(board.OppositePosition(), ghost.opposite));
            if ((redWall && Same(p, board.PrimaryPosition()) && !Same(q, board.OppositePosition())) ||
                (blueWall && Same(q, board.OppositePosition()) && !Same(p, board.PrimaryPosition()))) ++wallStops;
        }
        assert(board.IsWon() && board.MoveCount() == par);
        if (level == 7) assert(wallStops >= 1);
        std::cout << "Level " << level << ": par " << par << ", " << initial.statesVisited
            << " states, all " << par << " hint/route checks passed, " << wallStops << " wall stops\n";
    }
}
