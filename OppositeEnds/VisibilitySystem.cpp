#include "VisibilitySystem.h"

#include <algorithm>
#include <cstdlib>

bool VisibilitySystem::InBounds(int row, int col) const {
    return row >= 0 && col >= 0 && row < m_height && col < m_width;
}

bool VisibilitySystem::IsVisible(int row, int col) const {
    return InBounds(row, col) && m_visible[static_cast<std::size_t>(row * m_width + col)] != 0;
}

// Bresenham line of sight: a wall or closed door is visible, but the cells
// BEHIND it are not. All coordinates are checked before querying the board.
bool VisibilitySystem::ClearLine(const ObstacleSystem& board,
    const ObstacleSystem::Position& from, int row, int col) const {
    int x = from.col;
    int y = from.row;
    const int dx = std::abs(col - x);
    const int dy = std::abs(row - y);
    const int sx = x < col ? 1 : -1;
    const int sy = y < row ? 1 : -1;
    int error = dx - dy;
    while (x != col || y != row) {
        // Never block on the source; the target wall itself may be revealed.
        if (!(x == from.col && y == from.row)) {
            const ObstacleSystem::Position pos{ y, x };
            if (board.IsWall(pos) || (board.IsDoor(pos) && !board.IsDoorOpen()))
                return false;
        }
        const int twice = 2 * error;
        if (twice > -dy) { error -= dy; x += sx; }
        if (twice < dx) { error += dx; y += sy; }
    }
    return true;
}

void VisibilitySystem::Calculate(const ObstacleSystem& board, int radius) {
    m_width = board.Width();
    m_height = board.Height();
    m_visible.assign(static_cast<std::size_t>(m_width * m_height), 0);
    radius = std::max(0, radius);

    const ObstacleSystem::Position astronauts[] = {
        board.PrimaryPosition(), board.OppositePosition()
    };
    for (const auto& astronaut : astronauts) {
        if (!InBounds(astronaut.row, astronaut.col)) continue;
        const int rowStart = std::max(0, astronaut.row - radius);
        const int rowEnd = std::min(m_height - 1, astronaut.row + radius);
        const int colStart = std::max(0, astronaut.col - radius);
        const int colEnd = std::min(m_width - 1, astronaut.col + radius);
        for (int row = rowStart; row <= rowEnd; ++row) {
            for (int col = colStart; col <= colEnd; ++col) {
                const int dr = row - astronaut.row;
                const int dc = col - astronaut.col;
                if (dr * dr + dc * dc > radius * radius) continue;
                if (ClearLine(board, astronaut, row, col))
                    m_visible[static_cast<std::size_t>(row * m_width + col)] = 1;
            }
        }
    }
}
