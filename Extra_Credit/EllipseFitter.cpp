#include "EllipseFitter.h"
#include <cmath>
#include <algorithm>

namespace
{
    // Relative pivot tolerance: a pivot is treated as "zero" only once it
    // has collapsed to a tiny fraction of the largest entry Gaussian
    // elimination has seen so far, not against a fixed absolute number.
    // The conic least-squares matrix mixes terms like x^2*x^2 with plain
    // x, so its entries routinely span 1e0 to 1e8 for points spread
    // across a few hundred pixels; an absolute tolerance (or float
    // precision) misreads that normal spread as singularity.
    const double kRelativePivotEpsilon = 1e-10;
    const double kPi = 3.14159265358979323846;
}

bool EllipseFitter::solveLinearSystem(double* M, double* rhs, int n, double* outCoeffs)
{
    // Augmented matrix, row-major, (n) x (n+1), stored in a flat local
    // buffer (n is always 5 here, but kept generic/readable).
    std::vector<double> A(static_cast<size_t>(n) * (n + 1));
    auto at = [&](int r, int c) -> double& { return A[static_cast<size_t>(r) * (n + 1) + c]; };

    double maxMagnitude = 0.0;
    for (int r = 0; r < n; ++r) {
        for (int c = 0; c < n; ++c) {
            at(r, c) = M[r * n + c];
            maxMagnitude = std::max(maxMagnitude, std::fabs(at(r, c)));
        }
        at(r, n) = rhs[r];
    }
    if (maxMagnitude <= 0.0) {
        return false;
    }
    const double absoluteFloor = maxMagnitude * kRelativePivotEpsilon;

    for (int col = 0; col < n; ++col) {
        int pivotRow = col;
        double pivotMag = std::fabs(at(col, col));
        for (int r = col + 1; r < n; ++r) {
            if (std::fabs(at(r, col)) > pivotMag) {
                pivotMag = std::fabs(at(r, col));
                pivotRow = r;
            }
        }
        if (pivotMag < absoluteFloor) {
            return false; // singular / degenerate point configuration
        }
        if (pivotRow != col) {
            for (int c = 0; c <= n; ++c) {
                std::swap(at(col, c), at(pivotRow, c));
            }
        }
        for (int r = col + 1; r < n; ++r) {
            const double factor = at(r, col) / at(col, col);
            for (int c = col; c <= n; ++c) {
                at(r, c) -= factor * at(col, c);
            }
        }
    }

    for (int r = n - 1; r >= 0; --r) {
        double sum = at(r, n);
        for (int c = r + 1; c < n; ++c) {
            sum -= at(r, c) * outCoeffs[c];
        }
        outCoeffs[r] = sum / at(r, r);
    }
    return true;
}

EllipseFitter::Result EllipseFitter::fit(const std::vector<float>& xs, const std::vector<float>& ys)
{
    Result result;

    const int n = static_cast<int>(xs.size());
    if (n < 5 || ys.size() != xs.size()) {
        result.status = Status::NotEnoughPoints;
        return result;
    }

    // Build and solve the 5x5 least-squares normal-equation system for
    // the linear model  A x^2 + B xy + C y^2 + D x + E y = 1, entirely
    // in double precision (see solveLinearSystem's comment for why).
    // Basis functions per point: [x^2, xy, y^2, x, y], target = 1.
    double S[5][5] = {{0}};
    double rhsAccum[5] = {0};

    for (int i = 0; i < n; ++i) {
        const double x = xs[i];
        const double y = ys[i];
        const double basis[5] = { x * x, x * y, y * y, x, y };
        for (int r = 0; r < 5; ++r) {
            for (int c = 0; c < 5; ++c) {
                S[r][c] += basis[r] * basis[c];
            }
            rhsAccum[r] += basis[r] * 1.0; // target value is always 1
        }
    }

    double coeffs[5] = { 0, 0, 0, 0, 0 };
    if (!solveLinearSystem(&S[0][0], rhsAccum, 5, coeffs)) {
        result.status = Status::DegenerateFit;
        return result;
    }

    const double A = coeffs[0];
    const double B = coeffs[1];
    const double C = coeffs[2];
    const double D = coeffs[3];
    const double E = coeffs[4];
    const double F = -1.0;

    // Must actually be an ellipse (not a hyperbola/parabola).
    const double discriminant = B * B - 4.0 * A * C;
    if (!(discriminant < 0.0)) {
        result.status = Status::NotAnEllipse;
        return result;
    }

    // Half-coefficient form: a x^2 + 2b xy + c y^2 + 2d x + 2e y + f = 0
    const double a = A;
    const double b = B / 2.0;
    const double c = C;
    const double d = D / 2.0;
    const double e = E / 2.0;
    const double f = F;

    const double det2x2 = a * c - b * b; // = -(B^2-4AC)/4, so > 0 for an ellipse
    if (std::fabs(det2x2) < 1e-12) {
        result.status = Status::DegenerateFit;
        return result;
    }

    // Center: solves [a b; b c] * [x0; y0] = [-d; -e].
    const double centerX = (b * e - c * d) / det2x2;
    const double centerY = (b * d - a * e) / det2x2;

    // Closed-form eigen-decomposition of the symmetric 2x2 matrix
    // [[a, b], [b, c]] (no library eigensolver required).
    const double trace = a + c;
    const double diff = a - c;
    const double rootTerm = std::sqrt(diff * diff + 4.0 * b * b);
    const double lambda0 = (trace - rootTerm) / 2.0;
    const double lambda1 = (trace + rootTerm) / 2.0;

    auto eigenvectorAngle = [&](double lambda) -> double {
        if (std::fabs(b) > 1e-12) {
            return std::atan2(lambda - a, b);
        }
        // b == 0: matrix is already diagonal; eigenvectors are the axes.
        return (std::fabs(lambda - a) < std::fabs(lambda - c)) ? 0.0 : (kPi / 2.0);
    };

    // Determinant of the full 3x3 quadratic-form matrix
    // [[a,b,d],[b,c,e],[d,e,f]], used to recover axis lengths.
    const double detFull = a * (c * f - e * e) - b * (b * f - e * d) + d * (b * e - c * d);

    const double axisSq0 = -detFull / (det2x2 * lambda0);
    const double axisSq1 = -detFull / (det2x2 * lambda1);

    if (!(axisSq0 > 0.0) || !(axisSq1 > 0.0) ||
        !std::isfinite(axisSq0) || !std::isfinite(axisSq1)) {
        result.status = Status::InvalidResult;
        return result;
    }

    const double axis0 = std::sqrt(axisSq0);
    const double axis1 = std::sqrt(axisSq1);

    double semiMajor, semiMinor, majorAngle;
    if (axis0 >= axis1) {
        semiMajor = axis0;
        semiMinor = axis1;
        majorAngle = eigenvectorAngle(lambda0);
    } else {
        semiMajor = axis1;
        semiMinor = axis0;
        majorAngle = eigenvectorAngle(lambda1);
    }

    if (!std::isfinite(centerX) || !std::isfinite(centerY) || !std::isfinite(majorAngle)) {
        result.status = Status::InvalidResult;
        return result;
    }

    result.status = Status::Success;
    result.centerX = static_cast<float>(centerX);
    result.centerY = static_cast<float>(centerY);
    result.semiMajor = static_cast<float>(semiMajor);
    result.semiMinor = static_cast<float>(semiMinor);
    result.rotationRadians = static_cast<float>(majorAngle);
    return result;
}
