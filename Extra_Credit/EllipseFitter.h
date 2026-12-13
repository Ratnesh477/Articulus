#ifndef EllipseFitter_h
#define EllipseFitter_h

#include <vector>

//! EllipseFitter implements the optional extra-credit task: fitting a
//! general (possibly rotated) ellipse to a set of selected grid points.
//!
//! Method: a linear least-squares fit of the conic
//!   A x^2 + B xy + C y^2 + D x + E y = 1
//! (i.e. the general conic a x^2+b xy+c y^2+d x+e y+f=0 with the scale
//! fixed by setting f = -1). This avoids needing a generalized
//! eigenvalue solver (which would pull in real linear-algebra library
//! code) at the cost of one known limitation: a true conic that passes
//! very close to the chosen origin (f ~ 0) cannot be represented this
//! way and will fit poorly. For the assignment's use case -- a handful
//! of points picked on a 20x20 on-screen grid, far from an arbitrary
//! coordinate origin -- this is not a practical concern, and is called
//! out in the algorithm write-up.
//!
//! Center, semi-axis lengths and rotation angle are then recovered in
//! closed form from the fitted conic's coefficients via the eigen-
//! decomposition of its symmetric 2x2 quadratic-form matrix (computed
//! directly, since a 2x2 symmetric matrix has a simple closed-form
//! eigendecomposition -- no iterative/library eigensolver needed).
class EllipseFitter
{
public:
    enum class Status
    {
        Success,
        NotEnoughPoints,   // fewer than 5 points selected
        DegenerateFit,     // singular linear system
        NotAnEllipse,      // fitted conic is not an ellipse (B^2-4AC >= 0)
        InvalidResult       // non-finite or non-positive axis lengths
    };

    struct Result
    {
        Status status = Status::NotEnoughPoints;
        float centerX = 0.0f;
        float centerY = 0.0f;
        float semiMajor = 0.0f;
        float semiMinor = 0.0f;
        float rotationRadians = 0.0f; // angle of the major axis
        bool ok() const { return status == Status::Success; }
    };

    static Result fit(const std::vector<float>& xs, const std::vector<float>& ys);

private:
    //! Solves an NxN linear system via Gaussian elimination with partial
    //! pivoting. Returns false if the system is (near) singular. Done in
    //! double precision with a *relative* pivot tolerance: the conic
    //! least-squares normal-equation matrix mixes terms like x^2*x^2 and
    //! plain x, so its entries can span many orders of magnitude even
    //! for a perfectly well-posed fit (condition numbers in the 1e7-1e8
    //! range are routine for points spread across a few hundred pixels).
    //! float precision and/or an absolute tolerance misidentify such
    //! fits as singular.
    static bool solveLinearSystem(double* M, double* rhs, int n, double* outCoeffs);
};

#endif // EllipseFitter_h
