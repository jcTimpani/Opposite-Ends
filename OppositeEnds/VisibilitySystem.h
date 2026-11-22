#pragma once

#include "ObstacleSystem.h"

#include <vector>

// Engine-independent two-astronaut field-of-view calculator.
// BOTH astronauts reveal tiles, but opaque walls and closed doors stop light.
class VisibilitySystem {
public:
    static constexpr int kDefaultRadius = 3;

    // Recomputes current visibility. Does not mutate gameplay state.
    void Calculate(const ObstacleSystem& board, int radius = kDefaultRadius);

    bool IsVisible(int row, int col) const;
    int Width() const { return m_width; }
    int Height() const { return m_height; }

private:
    int m_width = 0;
    int m_height = 0;
    std::vector<unsigned char> m_visible;

    bool InBounds(int row, int col) const;
    bool ClearLine(const ObstacleSystem& board,
        const ObstacleSystem::Position& from,
        int row, int col) const;
};
