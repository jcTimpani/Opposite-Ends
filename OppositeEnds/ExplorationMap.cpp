#include "ExplorationMap.h"

#include <algorithm>

bool ExplorationMap::IsExplored(int row, int col) const {
    const int width = m_vision.Width();
    if (row < 0 || col < 0 || row >= m_vision.Height() || col >= width)
        return false;
    return m_explored[static_cast<std::size_t>(row * width + col)] != 0;
}

void ExplorationMap::Reset(const ObstacleSystem& board, int radius) {
    m_radius = std::max(0, radius);
    m_exploredCount = 0;
    m_totalCount = 0;
    for (int row = 0; row < board.Height(); ++row)
        for (int col = 0; col < board.Width(); ++col)
            if (!board.IsEmpty({row, col})) ++m_totalCount;
    m_explored.assign(static_cast<std::size_t>(board.Width() * board.Height()), 0);
    m_vision.Calculate(board, m_radius);
    Refresh(board);
}

void ExplorationMap::Refresh(const ObstacleSystem& board) {
    if (board.Width() != m_vision.Width() || board.Height() != m_vision.Height() ||
        m_explored.size() != static_cast<std::size_t>(board.Width() * board.Height())) {
        Reset(board, m_radius);
        return;
    }
    m_vision.Calculate(board, m_radius);
    for (int row = 0; row < board.Height(); ++row) {
        for (int col = 0; col < board.Width(); ++col) {
            const std::size_t index = static_cast<std::size_t>(row * board.Width() + col);
            if (!board.IsEmpty({row, col}) &&
                m_vision.IsVisible(row, col) && !m_explored[index]) {
                m_explored[index] = 1;
                ++m_exploredCount;
            }
        }
    }
}
