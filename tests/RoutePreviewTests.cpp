#include "../OppositeEnds/RoutePreview.h"
#include "../OppositeEnds/PuzzleSolver.h"

#include <cassert>
#include <iostream>
#include <string>

static bool Same(RoutePreview::Position a, RoutePreview::Position b) {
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

static void TestRouteMatchesActualMovementsAndLeavesBoardIntact() {
    ObstacleSystem board;
    assert(board.LoadFromText("......\n.r.c..\n..h.b.\n......\n"));
    const auto hint = PuzzleSolver::Solve(board);
    assert(hint.status == PuzzleSolver::Status::Solved);
    assert(!hint.moves.empty() && hint.moves.size() <= 4);
    const auto forecast = RoutePreview::Predict(board, hint.moves);
    assert(forecast.steps.size() == hint.moves.size());
    assert(!forecast.stoppedEarly && !forecast.truncated);
    assert(Same(board.PrimaryPosition(), {1, 1}));
    assert(Same(board.OppositePosition(), {2, 4}));
    assert(board.MoveCount() == 0 && !board.Undo());

    ObstacleSystem actual = board;
    for (std::size_t i = 0; i < forecast.steps.size(); ++i) {
        assert(Move(actual, hint.moves[i]));
        assert(Same(actual.PrimaryPosition(), forecast.steps[i].primary));
        assert(Same(actual.OppositePosition(), forecast.steps[i].opposite));
        assert(actual.IsWon() == forecast.steps[i].wouldWin);
        assert(actual.IsLost() == forecast.steps[i].wouldLose);
    }
    assert(actual.IsWon());
    assert(board.MoveCount() == 0 && !board.IsWon());
}

static void TestPreviewLimitAndInvalidMoves() {
    ObstacleSystem board;
    assert(board.LoadFromText(".......c\n.r......\n........\nh.....b.\n"));
    const auto limited = RoutePreview::Predict(board, "DDDDDD", 2);
    assert(limited.steps.size() == 2 && limited.truncated);
    assert(!limited.stoppedEarly);
    const auto defaultLimit = RoutePreview::Predict(board, "DDDDDD");
    assert(defaultLimit.steps.size() == 4 && defaultLimit.truncated);
    const auto zero = RoutePreview::Predict(board, "DDDD", 0);
    assert(zero.steps.empty());
    const auto invalid = RoutePreview::Predict(board, "XDDD");
    assert(invalid.steps.empty() && invalid.stoppedEarly);
    assert(board.MoveCount() == 0 && !board.Undo());
}

static void TestIceCratesAndLoss() {
    ObstacleSystem board;
    assert(board.LoadFromText(
        "........\n"
        ".rkpdc..\n"
        "........\n"
        "h...b...\n"
        "........\n"));
    const auto crate = RoutePreview::Predict(board, "D", 1);
    assert(crate.steps.size() == 1);
    assert(crate.steps[0].crateSources.size() == 1);
    assert(crate.steps[0].crateDestinations.size() == 1);
    assert(Same(crate.steps[0].crateSources.front(), {1, 2}));
    assert(Same(crate.steps[0].crateDestinations.front(), {1, 3}));
    assert(board.IsCrate({1, 2}) && board.MoveCount() == 0);

    assert(board.LoadFromText("....c\n.ri..\n.....\nh..b.\n.....\n"));
    const auto ice = RoutePreview::Predict(board, "D", 1);
    assert(ice.steps.size() == 1);
    assert(Same(ice.steps[0].primary, {1, 3}));

    assert(board.LoadFromText("r.c.\n....\nh..b\n"));
    const auto fall = RoutePreview::Predict(board, "WDD", 3);
    assert(fall.steps.size() == 1);
    assert(fall.steps[0].wouldLose && fall.stoppedEarly);
    assert(!board.IsLost() && board.MoveCount() == 0);
}

int main() {
    TestRouteMatchesActualMovementsAndLeavesBoardIntact();
    TestPreviewLimitAndInvalidMoves();
    TestIceCratesAndLoss();
    std::cout << "Route previews: accurate positions, crate moves, ice, loss and no mutation passed.\n";
}
