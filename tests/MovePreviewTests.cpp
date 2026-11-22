#include "../OppositeEnds/MovePreview.h"
#include "../OppositeEnds/PuzzleSolver.h"

#include <cassert>
#include <iostream>

static bool At(MovePreview::Position p, int row, int col) {
    return p.row == row && p.col == col;
}

static void TestMirroredPreviewDoesNotMoveBoard() {
    ObstacleSystem board;
    assert(board.LoadFromText("......\n.r.c..\n..h.b.\n......\n"));
    const auto result = MovePreview::Simulate(board, 'D');
    assert(result.validInput && result.accepted);
    assert(At(result.primary, 1, 2));
    assert(At(result.opposite, 2, 3));
    assert(!result.wouldWin);
    assert(board.MoveCount() == 0);
    assert(At(board.PrimaryPosition(), 1, 1));
    assert(At(board.OppositePosition(), 2, 4));
    assert(!board.Undo());
    const auto invalid = MovePreview::Simulate(board, '?');
    assert(!invalid.validInput && !invalid.accepted);
}

static void TestCrateGateAndIcePreview() {
    ObstacleSystem board;
    assert(board.LoadFromText(
        "........\n"
        ".rkpdc..\n"
        "........\n"
        "h...b...\n"
        "........\n"));
    const auto preview = MovePreview::Simulate(board, 'D');
    assert(preview.accepted && preview.movedCrates.size() == 1);
    assert(preview.movedCrateSources.size() == 1);
    assert(At(preview.movedCrateSources.front(), 1, 2));
    assert(At(preview.movedCrates[0], 1, 3));
    assert(!board.IsDoorOpen());
    assert(board.IsCrate({1, 2}));
    assert(board.MoveCount() == 0);

    assert(board.LoadFromText("....c\n.ri..\n.....\nh..b.\n.....\n"));
    const auto ice = MovePreview::Simulate(board, 'D');
    assert(ice.accepted);
    assert(At(ice.primary, 1, 3));
    assert(At(board.PrimaryPosition(), 1, 1));
}

static void TestBlockedAndLossPreview() {
    ObstacleSystem board;
    assert(board.LoadFromText(
        "wwwwww\n"
        "wr.c.w\n"
        "w.hb.w\n"
        "wwwwww\n"));
    const auto blocked = MovePreview::Simulate(board, 'W');
    assert(blocked.validInput && !blocked.accepted);
    assert(board.MoveCount() == 0);

    assert(board.LoadFromText("r.c.\n....\nh..b\n"));
    const auto fall = MovePreview::Simulate(board, 'W');
    assert(fall.accepted && fall.wouldLose);
    assert(!board.IsLost());
    assert(board.MoveCount() == 0);
}

static void TestSolverHintMatchesPreview() {
    ObstacleSystem board;
    assert(board.LoadFromText("......\n.r.c..\n..h.b.\n......\n"));
    const auto hint = PuzzleSolver::Solve(board);
    assert(hint.status == PuzzleSolver::Status::Solved);
    assert(!hint.moves.empty());
    const auto ghost = MovePreview::Simulate(board, hint.moves[0]);
    assert(ghost.accepted);
    assert(At(ghost.primary, 1, 2));
    assert(At(ghost.opposite, 2, 3));
    assert(board.MoveCount() == 0);
}

int main() {
    TestMirroredPreviewDoesNotMoveBoard();
    TestCrateGateAndIcePreview();
    TestBlockedAndLossPreview();
    TestSolverHintMatchesPreview();
    std::cout << "Ghost move previews, crates, ice and no-mutation tests passed.\n";
}
