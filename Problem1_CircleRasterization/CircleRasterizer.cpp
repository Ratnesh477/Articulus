#include "CircleRasterizer.h"
#include "GeometryUtils.h"
#include <cmath>
#include <limits>
#include <algorithm>

namespace
{
    const float kPi = 3.14159265358979323846f;
}

int CircleRasterizer::sectorCountFor(const GridModel& grid, float radius)
{
    const float avgSpacing = 0.5f * (grid.horizontalSpacing() + grid.verticalSpacing());
    if (avgSpacing <= 0.0f) {
        return 72;
    }
    const float circumference = 2.0f * kPi * radius;
    int sectors = static_cast<int>(std::round(circumference / avgSpacing));
    // Clamp: at least 8 sectors so tiny circles still get a reasonable
    // sweep, at most 360 so huge circles don't do needless work.
    sectors = std::max(8, std::min(sectors, 360));
    return sectors;
}

CircleRasterizer::Result CircleRasterizer::rasterize(const GridModel& grid, float centerX, float centerY, float radius)
{
    Result result;

    // Zero/negative radius: nothing to rasterize. Handled explicitly so a
    // degenerate drag (mouse released without moving) never crashes.
    if (radius <= 0.0f) {
        return result;
    }

    const int numSectors = sectorCountFor(grid, radius);
    const float avgSpacing = 0.5f * (grid.horizontalSpacing() + grid.verticalSpacing());
    // A candidate must be within roughly one grid spacing of the ideal
    // circumference to be accepted at all; otherwise that sector is left
    // empty rather than forcing a poor match (e.g. a circle much larger
    // or smaller than the whole grid).
    const float toleranceCap = std::max(avgSpacing, 1.0f);

    std::vector<int> bestIndexForSector(numSectors, -1);
    std::vector<float> bestErrorForSector(numSectors, std::numeric_limits<float>::max());

    const std::vector<GridPoint>& points = grid.points();
    for (int i = 0; i < static_cast<int>(points.size()); ++i) {
        const float dx = points[i].x - centerX;
        const float dy = points[i].y - centerY;
        const float d = std::sqrt(dx * dx + dy * dy);
        const float e = std::fabs(d - radius);

        float angle = std::atan2(dy, dx); // range (-pi, pi]
        int sector = static_cast<int>(std::floor((angle + kPi) / (2.0f * kPi) * numSectors));
        sector = std::max(0, std::min(sector, numSectors - 1));

        if (e < bestErrorForSector[sector]) {
            bestErrorForSector[sector] = e;
            bestIndexForSector[sector] = i;
        }
    }

    for (int s = 0; s < numSectors; ++s) {
        if (bestIndexForSector[s] >= 0 && bestErrorForSector[s] <= toleranceCap) {
            result.selectedIndices.push_back(bestIndexForSector[s]);
        }
    }

    // Different sectors can legitimately pick the same nearest point (for
    // small circles with few nearby grid points); de-duplicate.
    std::sort(result.selectedIndices.begin(), result.selectedIndices.end());
    result.selectedIndices.erase(std::unique(result.selectedIndices.begin(), result.selectedIndices.end()),
                                  result.selectedIndices.end());

    if (result.selectedIndices.empty()) {
        return result;
    }

    float minDist = std::numeric_limits<float>::max();
    float maxDist = 0.0f;
    for (int idx : result.selectedIndices) {
        const float d = GeometryUtils::distance(points[idx].x, points[idx].y, centerX, centerY);
        minDist = std::min(minDist, d);
        maxDist = std::max(maxDist, d);
    }

    result.innerRadius = minDist;
    result.outerRadius = maxDist;
    result.hasSelection = true;
    return result;
}
