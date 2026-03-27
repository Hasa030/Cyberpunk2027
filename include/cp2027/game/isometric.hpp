#pragma once

namespace cp2027::game {

struct TileCoord {
    int x {};
    int y {};
    bool operator==(const TileCoord& o) const { return x == o.x && y == o.y; }
    bool operator!=(const TileCoord& o) const { return !(*this == o); }
};

struct ScreenCoord {
    int x {};
    int y {};
};

struct TileMetrics {
    int width {64};
    int height {32};
};

ScreenCoord grid_to_isometric(TileCoord coord, TileMetrics metrics = {});

/// Manhattan distance
inline int manhattan(TileCoord a, TileCoord b) {
    int dx = a.x - b.x;
    int dy = a.y - b.y;
    return (dx < 0 ? -dx : dx) + (dy < 0 ? -dy : dy);
}

}  // namespace cp2027::game
