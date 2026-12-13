#ifndef CircleFitter_h
#define CircleFitter_h

#include <vector>

//! CircleFitter implements Problem 2's core algorithm: algebraic
//! least-squares circle fitting (Kasa's method) through Gaussian
//! elimination with partial pivoting, as recommended by the assignment.
//!
//! Given points (x_i, y_i), it fits a circle x^2+y^2+Ax+By+C=0 by solving
//! the 3x3 least-squares normal-equation system for A, B, C, then
//! recovers:
//!   center  a = -A/2, b = -B/2
//!   radius  r = sqrt(A^2/4 + B^2/4 - C)
class CircleFitter
{
public:
    enum class Status
    {
        Success,
        NotEnoughPoints,     // fewer than 3 points selected
        DegenerateFit,       // collinear / singular system
        InvalidResult        // negative radius^2 or non-finite result
    };

    struct Result
    {
        Status status = Status::NotEnoughPoints;
        float centerX = 0.0f;
        float centerY = 0.0f;
        float radius = 0.0f;
        bool ok() const { return status == Status::Success; }
    };

    //! Fits a circle to the given (x, y) pixel coordinates.
    static Result fit(const std::vector<float>& xs, const std::vector<float>& ys);

private:
    //! Solves the 3x3 linear system M * coeffs = rhs using Gaussian
    //! elimination with partial pivoting, in double precision with a
    //! tolerance relative to the matrix's own scale. Returns false if
    //! the system is numerically singular (near-collinear/degenerate
    //! point set). See EllipseFitter::solveLinearSystem for why double
    //! precision and a relative tolerance matter: the normal-equation
    //! matrix mixes x^2-scale and plain-x-scale terms, so a fixed
    //! absolute/float tolerance can misreport a well-posed fit as
    //! singular.
    static bool solve3x3(double M[3][3], double rhs[3], double outCoeffs[3]);
};

#endif // CircleFitter_h
