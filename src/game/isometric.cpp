#include "cp2027/game/isometric.hpp"

namespace cp2027::game {

ScreenCoord grid_to_isometric(TileCoord coord, TileMetrics metrics) {
    return {
        (coord.x - coord.y) * (metrics.width / 2),
        (coord.x + coord.y) * (metrics.height / 2),
    };
}

}  // namespace cp2027::game
