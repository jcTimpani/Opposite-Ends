#pragma once

#include "VisibilitySystem.h"

#include <vector>

// Remembers what either astronaut has scouted while keeping current vision
// separate, so old areas dim instead of disappearing completely.
class ExplorationMap {
public:
    void Reset(const ObstacleSystem& board, int radius = VisibilitySystem::kDefaultRadius);
    void Refresh(const ObstacleSystem& board);

    bool IsVisible(int row, int col) const { return m_vision.IsVisible(row, col); }
    bool IsExplored(int row, int col) const;
    int ExploredCount() const { return m_exploredCount; }
    // Void cells ('-') are not playable or explorable, so never count them.
    int TotalCount() const { return m_totalCount; }

private:
    VisibilitySystem m_vision;
    std::vector<unsigned char> m_explored;
    int m_radius = VisibilitySystem::kDefaultRadius;
    int m_exploredCount = 0;
    int m_totalCount = 0;
};
