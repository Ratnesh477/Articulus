#include "GeometryUtils.h"
#include <cmath>
#include <limits>

namespace GeometryUtils
{
    float distance(float x1, float y1, float x2, float y2)
    {
        const float dx = x2 - x1;
        const float dy = y2 - y1;
        return std::sqrt(dx * dx + dy * dy);
    }

    int findNearestPoint(const std::vector<GridPoint>& points,
                          float pixelX, float pixelY,
                          float maxPickDistance)
    {
        int bestIndex = -1;
        float bestDistance = std::numeric_limits<float>::max();

        for (int i = 0; i < static_cast<int>(points.size()); ++i) {
            const float d = distance(pixelX, pixelY, points[i].x, points[i].y);
            if (d < bestDistance) {
                bestDistance = d;
                bestIndex = i;
            }
        }

        if (bestIndex >= 0 && bestDistance <= maxPickDistance) {
            return bestIndex;
        }
        return -1;
    }

    bool areCollinear(float x1, float y1,
                       float x2, float y2,
                       float x3, float y3,
                       float epsilon)
    {
        // Twice the signed area of the triangle formed by the three points.
        const float area2 = (x2 - x1) * (y3 - y1) - (x3 - x1) * (y2 - y1);
        return std::fabs(area2) < epsilon;
    }
}
