#include "CircleFitter.h"
#include <cmath>
#include <algorithm>

namespace
{
    // See EllipseFitter::solveLinearSystem's comment: a *relative*
    // tolerance (a fraction of the largest matrix entry) is used instead
    // of a fixed absolute one, since Sxx/Syy/Sxy can be orders of
    // magnitude larger than Sx/Sy/n for points spread across a few
    // hundred pixels, yet the system is still perfectly well-posed.
    const double kRelativePivotEpsilon = 1e-10;
}

bool CircleFitter::solve3x3(double M[3][3], double rhs[3], double outCoeffs[3])
{
    // Gaussian elimination with partial pivoting on the augmented matrix
    // [M | rhs]. Operates on a local copy so the caller's inputs are left
    // untouched.
    double A[3][4];
    double maxMagnitude = 0.0;
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            A[r][c] = M[r][c];
            maxMagnitude = std::max(maxMagnitude, std::fabs(A[r][c]));
        }
        A[r][3] = rhs[r];
    }
    if (maxMagnitude <= 0.0) {
        return false;
    }
    const double absoluteFloor = maxMagnitude * kRelativePivotEpsilon;

    for (int col = 0; col < 3; ++col) {
        // Partial pivoting: swap in the row with the largest magnitude
        // entry in this column to improve numerical stability.
        int pivotRow = col;
        double pivotMag = std::fabs(A[col][col]);
        for (int r = col + 1; r < 3; ++r) {
            if (std::fabs(A[r][col]) > pivotMag) {
                pivotMag = std::fabs(A[r][col]);
                pivotRow = r;
            }
        }
        if (pivotMag < absoluteFloor) {
            // Singular (or effectively singular) system: the selected
            // points are collinear, repeated, or otherwise degenerate.
            return false;
        }
        if (pivotRow != col) {
            for (int c = 0; c < 4; ++c) {
                std::swap(A[col][c], A[pivotRow][c]);
            }
        }

        for (int r = col + 1; r < 3; ++r) {
            const double factor = A[r][col] / A[col][col];
            for (int c = col; c < 4; ++c) {
                A[r][c] -= factor * A[col][c];
            }
        }
    }

    // Back-substitution.
    for (int r = 2; r >= 0; --r) {
        double sum = A[r][3];
        for (int c = r + 1; c < 3; ++c) {
            sum -= A[r][c] * outCoeffs[c];
        }
        outCoeffs[r] = sum / A[r][r];
    }

    return true;
}

CircleFitter::Result CircleFitter::fit(const std::vector<float>& xs, const std::vector<float>& ys)
{
    Result result;

    const int n = static_cast<int>(xs.size());
    if (n < 3 || ys.size() != xs.size()) {
        result.status = Status::NotEnoughPoints;
        return result;
    }

    // Accumulate the summations for the 3x3 least-squares normal-equation
    // system described in the assignment:
    //   Sxx*A + Sxy*B + Sx*C  = -Sx3
    //   Sxy*A + Syy*B + Sy*C  = -Sy3
    //   Sx*A  + Sy*B  + n*C   = -S2
    // where Sx3 = sum(x*(x^2+y^2)), Sy3 = sum(y*(x^2+y^2)), S2 = sum(x^2+y^2).
    double Sxx = 0.0, Syy = 0.0, Sxy = 0.0, Sx = 0.0, Sy = 0.0;
    double Sx3 = 0.0, Sy3 = 0.0, S2 = 0.0;

    for (int i = 0; i < n; ++i) {
        const double x = xs[i];
        const double y = ys[i];
        const double x2y2 = x * x + y * y;
        Sxx += x * x;
        Syy += y * y;
        Sxy += x * y;
        Sx += x;
        Sy += y;
        Sx3 += x * x2y2;
        Sy3 += y * x2y2;
        S2 += x2y2;
    }

    double M[3][3] = {
        { Sxx, Sxy, Sx },
        { Sxy, Syy, Sy },
        { Sx,  Sy,  static_cast<double>(n) }
    };
    double rhs[3] = { -Sx3, -Sy3, -S2 };
    double coeffs[3] = { 0.0, 0.0, 0.0 };

    if (!solve3x3(M, rhs, coeffs)) {
        result.status = Status::DegenerateFit;
        return result;
    }

    const double A = coeffs[0];
    const double B = coeffs[1];
    const double C = coeffs[2];

    const double centerX = -A / 2.0;
    const double centerY = -B / 2.0;
    const double radiusSq = (A * A + B * B) / 4.0 - C;

    if (!(radiusSq > 0.0) || !std::isfinite(radiusSq) ||
        !std::isfinite(centerX) || !std::isfinite(centerY)) {
        result.status = Status::InvalidResult;
        return result;
    }

    result.status = Status::Success;
    result.centerX = static_cast<float>(centerX);
    result.centerY = static_cast<float>(centerY);
    result.radius = static_cast<float>(std::sqrt(radiusSq));
    return result;
}
