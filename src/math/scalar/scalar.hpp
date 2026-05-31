#ifndef DELTA_GRFX_MATH_SCALAR_SCALAR_HPP
#define DELTA_GRFX_MATH_SCALAR_SCALAR_HPP

#include "core/types.hpp"
#include "math/scalar/concepts.hpp"

#include <cmath>
#include <limits>

namespace delta::grfx::math {

    using Scalar = core::f32;

    template<ScalarLike T>
    inline constexpr T kPiV = static_cast<T>(3.14159265358979323846264338327950288L);

    template<ScalarLike T>
    inline constexpr T kTwoPiV = T{2} * kPiV<T>;

    template<ScalarLike T>
    inline constexpr T kHalfPiV = T{0.5} * kPiV<T>;

    template<ScalarLike T>
    inline constexpr T kDegToRadV = kPiV<T> / T{180};

    template<ScalarLike T>
    inline constexpr T kRadToDegV = T{180} / kPiV<T>;

    template<ScalarLike T>
    inline constexpr T kEpsilonV = static_cast<T>(0);

    template<>
    inline constexpr core::f32 kEpsilonV<core::f32> = 1.0e-6F;

    template<>
    inline constexpr core::f64 kEpsilonV<core::f64> = 1.0e-12;

    template<FloatingScalarLike T>
    inline constexpr T kInfinityV = std::numeric_limits<T>::infinity();

    template<FloatingScalarLike T>
    inline constexpr T kQuietNaNV = std::numeric_limits<T>::quiet_NaN();

    template<FloatingScalarLike T>
    inline constexpr T kMaxFiniteV = std::numeric_limits<T>::max();

    template<FloatingScalarLike T>
    inline constexpr T kLowestFiniteV = std::numeric_limits<T>::lowest();

    template<FloatingScalarLike T>
    inline constexpr T kMinPositiveNormalV = std::numeric_limits<T>::min();

    inline constexpr Scalar kPi                = kPiV<Scalar>;
    inline constexpr Scalar kTwoPi             = kTwoPiV<Scalar>;
    inline constexpr Scalar kHalfPi            = kHalfPiV<Scalar>;
    inline constexpr Scalar kDegToRad          = kDegToRadV<Scalar>;
    inline constexpr Scalar kRadToDeg          = kRadToDegV<Scalar>;
    inline constexpr Scalar kEpsilon           = kEpsilonV<Scalar>;
    inline constexpr Scalar kInfinity          = kInfinityV<Scalar>;
    inline constexpr Scalar kQuietNaN          = kQuietNaNV<Scalar>;
    inline constexpr Scalar kMaxFinite         = kMaxFiniteV<Scalar>;
    inline constexpr Scalar kLowestFinite      = kLowestFiniteV<Scalar>;
    inline constexpr Scalar kMinPositiveNormal = kMinPositiveNormalV<Scalar>;

    template<ScalarLike T>
    [[nodiscard]] constexpr T abs(T value) noexcept {
        return value < T{0} ? -value : value;
    }

    template<ScalarLike T>
    [[nodiscard]] constexpr T minimum(T lhs, T rhs) noexcept {
        return lhs < rhs ? lhs : rhs;
    }

    template<ScalarLike T>
    [[nodiscard]] constexpr T maximum(T lhs, T rhs) noexcept {
        return lhs > rhs ? lhs : rhs;
    }

    template<ScalarLike T>
    [[nodiscard]] constexpr T clamp(T value, T lower_bound, T upper_bound) noexcept {
        return minimum(maximum(value, lower_bound), upper_bound);
    }

    template<ScalarLike T>
    [[nodiscard]] constexpr T saturate(T value) noexcept {
        return clamp(value, T{0}, T{1});
    }

    template<ScalarLike T>
    [[nodiscard]] constexpr T square(T value) noexcept {
        return value * value;
    }

    template<ScalarLike T>
    [[nodiscard]] constexpr T lerp(T start, T end, T t) noexcept {
        return start + (end - start) * t;
    }

    template<ScalarLike T>
    [[nodiscard]] constexpr T radians(T degrees) noexcept {
        return degrees * kDegToRadV<T>;
    }

    template<ScalarLike T>
    [[nodiscard]] constexpr T degrees(T radians) noexcept {
        return radians * kRadToDegV<T>;
    }

    template<ScalarLike T>
    [[nodiscard]] constexpr bool isNearlyZero(T value, T epsilon = kEpsilonV<T>) noexcept {
        return abs(value) <= epsilon;
    }

    template<ScalarLike T>
    [[nodiscard]] constexpr bool isNearlyEqual(T lhs, T rhs, T epsilon = kEpsilonV<T>) noexcept {
        return isNearlyZero(lhs - rhs, epsilon);
    }

    template<ArithmeticScalarLike T>
    [[nodiscard]] bool isFinite(T value) noexcept {
        if constexpr (FloatingScalarLike<T>) {
            return std::isfinite(value);
        } else {
            return true;
        }
    }

    template<ArithmeticScalarLike T>
    [[nodiscard]] bool isNaN(T value) noexcept {
        if constexpr (FloatingScalarLike<T>) {
            return std::isnan(value);
        } else {
            return false;
        }
    }

    template<ArithmeticScalarLike T>
    [[nodiscard]] bool isInf(T value) noexcept {
        if constexpr (FloatingScalarLike<T>) {
            return std::isinf(value);
        } else {
            return false;
        }
    }

} // namespace delta::grfx::math

#endif // DELTA_GRFX_MATH_SCALAR_SCALAR_HPP
