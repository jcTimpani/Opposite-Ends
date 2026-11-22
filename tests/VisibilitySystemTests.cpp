#include "../OppositeEnds/ExplorationMap.h"
#include "../OppositeEnds/VisibilitySystem.h"

#include <cassert>
#include <iostream>

static void TestBothAstronautsAndWallOcclusion() {
    ObstacleSystem board;
    assert(board.LoadFromText(
        "r.w....\n"
        ".......\n"
        ".......\n"
        ".......\n"
        "....bch\n"));
    VisibilitySystem vision;
    vision.Calculate(board, 4);
    assert(vision.IsVisible(0, 0));
    assert(vision.IsVisible(4, 4));
    assert(vision.IsVisible(0, 2)); // Wall itself can be seen.
    assert(!vision.IsVisible(0, 3)); // Wall hides what is behind it.
    assert(!vision.IsVisible(-1, 0));
    assert(!vision.IsVisible(100, 100));
    vision.Calculate(board, 0);
    assert(vision.IsVisible(0, 0));
    assert(vision.IsVisible(4, 4));
    assert(!vision.IsVisible(0, 1));
}

static void TestClosedDoorBlocksVision() {
    ObstacleSystem board;
    assert(board.LoadFromText(
        "rpd.c..\n"
        ".......\n"
        "h.....b\n"));
    VisibilitySystem vision;
    vision.Calculate(board, 3);
    assert(vision.IsVisible(0, 2));
    assert(!vision.IsVisible(0, 3));
    assert(board.TryMove(0, 1)); // Red activates the plate; door opens.
    assert(board.IsDoorOpen());
    vision.Calculate(board, 3);
    assert(vision.IsVisible(0, 3));
}

static void TestExploredMemoryUndoAndReset() {
    ObstacleSystem board;
    assert(board.LoadFromText(
        "r......c\n"
        "........\n"
        "........\n"
        "h......b\n"));
    ExplorationMap exploration;
    exploration.Reset(board, 1);
    const int startingCount = exploration.ExploredCount();
    assert(startingCount > 0);
    assert(!exploration.IsExplored(0, 4));
    assert(board.TryMove(0, 1));
    exploration.Refresh(board);
    assert(exploration.IsExplored(0, 2));
    const int afterMove = exploration.ExploredCount();
    assert(afterMove > startingCount);
    assert(board.Undo());
    exploration.Refresh(board);
    assert(!exploration.IsVisible(0, 2));
    assert(exploration.IsExplored(0, 2)); // Knowledge persists after Undo.
    assert(exploration.ExploredCount() == afterMove);
    exploration.Reset(board, 1);
    assert(!exploration.IsExplored(0, 2)); // Reset clears the fog memory.
    assert(exploration.ExploredCount() == startingCount);
    assert(!exploration.IsExplored(-1, 0));
}


static void TestVoidCellsExcludedFromProgress() {
    ObstacleSystem board;
    assert(board.LoadFromText(
        "r..--.c\n"
        "...--..\n"
        "h..--.b\n"));
    ExplorationMap exploration;
    exploration.Reset(board, 1);
    assert(exploration.TotalCount() == 15); // 21 cells, six are void.
    assert(exploration.ExploredCount() > 0);
    assert(exploration.ExploredCount() <= 15);
    assert(!exploration.IsExplored(0, 3));
    assert(!exploration.IsExplored(1, 4));
    assert(board.TryMove(0, 1));
    exploration.Refresh(board);
    assert(exploration.ExploredCount() <= exploration.TotalCount());
    assert(!exploration.IsExplored(2, 3));
    assert(board.Undo());
    exploration.Refresh(board);
    assert(exploration.TotalCount() == 15);
    exploration.Reset(board, 1);
    assert(exploration.TotalCount() == 15);
}

int main() {
    TestBothAstronautsAndWallOcclusion();
    TestClosedDoorBlocksVision();
    TestExploredMemoryUndoAndReset();
    TestVoidCellsExcludedFromProgress();
    std::cout << "Visibility, occlusion, dual-astronaut vision and exploration tests passed.\n";
}
