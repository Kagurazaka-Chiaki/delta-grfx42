#ifndef DELTA_GRFX_MATH_VECTOR_VEC_OPS_HPP
#define DELTA_GRFX_MATH_VECTOR_VEC_OPS_HPP

#include "math/scalar/scalar.hpp"
#include "math/vector/concepts.hpp"

#include <cmath>
#include <cstddef>
#include <optional>

namespace delta::grfx::math {

    template<ArithmeticVectorLike VectorT>
    [[nodiscard]] constexpr VectorT operator+(VectorT lhs, VectorT rhs) noexcept {
        VectorT result{};
        for (std::size_t index = 0; index < VectorT::kDimension; ++index) {
            result[index] = lhs[index] + rhs[index];
        }
        return result;
    }

    template<ArithmeticVectorLike VectorT>
    [[nodiscard]] constexpr VectorT operator-(VectorT lhs, VectorT rhs) noexcept {
        VectorT result{};
        for (std::size_t index = 0; index < VectorT::kDimension; ++index) {
            result[index] = lhs[index] - rhs[index];
        }
        return result;
    }

    template<ArithmeticVectorLike VectorT>
    [[nodiscard]] constexpr VectorT operator-(VectorT value) noexcept {
        VectorT result{};
        for (std::size_t index = 0; index < VectorT::kDimension; ++index) {
            result[index] = -value[index];
        }
        return result;
    }

    template<ArithmeticVectorLike VectorT>
    [[nodiscard]] constexpr VectorT operator*(VectorT value, typename VectorT::ValueType scalar) noexcept {
        VectorT result{};
        for (std::size_t index = 0; index < VectorT::kDimension; ++index) {
            result[index] = value[index] * scalar;
        }
        return result;
    }

    template<ArithmeticVectorLike VectorT>
    [[nodiscard]] constexpr VectorT operator*(typename VectorT::ValueType scalar, VectorT value) noexcept {
        return value * scalar;
    }

    template<ArithmeticVectorLike VectorT>
    [[nodiscard]] constexpr VectorT operator/(VectorT value, typename VectorT::ValueType scalar) noexcept {
        VectorT result{};
        for (std::size_t index = 0; index < VectorT::kDimension; ++index) {
            result[index] = value[index] / scalar;
        }
        return result;
    }

    template<ArithmeticVectorLike VectorT>
    constexpr VectorT &operator+=(VectorT &lhs, VectorT rhs) noexcept {
        lhs = lhs + rhs;
        return lhs;
    }

    template<ArithmeticVectorLike VectorT>
    constexpr VectorT &operator-=(VectorT &lhs, VectorT rhs) noexcept {
        lhs = lhs - rhs;
        return lhs;
    }

    template<ArithmeticVectorLike VectorT>
    constexpr VectorT &operator*=(VectorT &value, typename VectorT::ValueType scalar) noexcept {
        value = value * scalar;
        return value;
    }

    template<ArithmeticVectorLike VectorT>
    constexpr VectorT &operator/=(VectorT &value, typename VectorT::ValueType scalar) noexcept {
        value = value / scalar;
        return value;
    }

    template<ArithmeticVectorLike VectorT>
    [[nodiscard]] constexpr typename VectorT::ValueType dot(VectorT lhs, VectorT rhs) noexcept {
        typename VectorT::ValueType result{};
        for (std::size_t index = 0; index < VectorT::kDimension; ++index) {
            result += lhs[index] * rhs[index];
        }
        return result;
    }

    template<ArithmeticVectorLike VectorT>
    [[nodiscard]] constexpr typename VectorT::ValueType normSquared(VectorT value) noexcept {
        return dot(value, value);
    }

    template<FloatingVectorLike VectorT>
    [[nodiscard]] constexpr bool isNearlyZero(VectorT value, typename VectorT::ValueType epsilon = kEpsilonV<typename VectorT::ValueType>) noexcept {
        return normSquared(value) <= epsilon * epsilon;
    }

    template<ArithmeticVectorLike VectorT>
    [[nodiscard]] bool isFinite(VectorT value) noexcept {
        for (std::size_t index = 0; index < VectorT::kDimension; ++index) {
            if (!isFinite(value[index])) {
                return false;
            }
        }
        return true;
    }

    template<ArithmeticVectorLike VectorT>
    [[nodiscard]] bool isNaN(VectorT value) noexcept {
        for (std::size_t index = 0; index < VectorT::kDimension; ++index) {
            if (isNaN(value[index])) {
                return true;
            }
        }
        return false;
    }

    template<ArithmeticVectorLike VectorT>
    [[nodiscard]] bool isInf(VectorT value) noexcept {
        for (std::size_t index = 0; index < VectorT::kDimension; ++index) {
            if (isInf(value[index])) {
                return true;
            }
        }
        return false;
    }

    template<FloatingVectorLike VectorT>
    [[nodiscard]] typename VectorT::ValueType stableLength(VectorT value) noexcept {
        using T = typename VectorT::ValueType;

        T scale{};
        for (std::size_t index = 0; index < VectorT::kDimension; ++index) {
            scale = maximum(scale, abs(value[index]));
        }
        if (scale == T{0}) {
            return T{0};
        }

        T sum{};
        for (std::size_t index = 0; index < VectorT::kDimension; ++index) {
            T const component = value[index] / scale;
            sum += component * component;
        }
        return scale * std::sqrt(sum);
    }

    template<FloatingVectorLike VectorT>
    [[nodiscard]] typename VectorT::ValueType length(VectorT value) noexcept {
        return stableLength(value);
    }

    template<FloatingVectorLike VectorT>
    [[nodiscard]] std::optional<typename VectorT::ValueType> safeLength(VectorT value) noexcept {
        using T = typename VectorT::ValueType;

        if (!isFinite(value)) {
            return std::nullopt;
        }

        T const result = stableLength(value);
        if (!isFinite(result)) {
            return std::nullopt;
        }
        return result;
    }

    template<FloatingVectorLike VectorT>
    [[nodiscard]] typename VectorT::ValueType stableNorm(VectorT value, int order = 2) noexcept {
        using T = typename VectorT::ValueType;

        if (order < 0) {
            return T{0};
        }
        if (order == 0) {
            T result = abs(value[0]);
            for (std::size_t index = 1; index < VectorT::kDimension; ++index) {
                result = maximum(result, abs(value[index]));
            }
            return result;
        }
        if (order == 1) {
            T result{};
            for (std::size_t index = 0; index < VectorT::kDimension; ++index) {
                result += abs(value[index]);
            }
            return result;
        }
        if (order == 2) {
            return stableLength(value);
        }

        T result{};
        if (order == 3) {
            for (std::size_t index = 0; index < VectorT::kDimension; ++index) {
                T const component = abs(value[index]);
                result += component * component * component;
            }
            return std::cbrt(result);
        }

        T const exponent = static_cast<T>(order);
        for (std::size_t index = 0; index < VectorT::kDimension; ++index) {
            result += std::pow(abs(value[index]), exponent);
        }
        return std::pow(result, T{1} / exponent);
    }

    template<FloatingVectorLike VectorT>
    [[nodiscard]] typename VectorT::ValueType norm(VectorT value, int order = 2) noexcept {
        return stableNorm(value, order);
    }

    template<FloatingVectorLike VectorT>
    [[nodiscard]] std::optional<typename VectorT::ValueType> safeNorm(VectorT value, int order = 2) noexcept {
        if (order < 0 || !isFinite(value)) {
            return std::nullopt;
        }

        typename VectorT::ValueType const result = stableNorm(value, order);
        if (!isFinite(result)) {
            return std::nullopt;
        }
        return result;
    }

    template<FloatingVectorLike VectorT>
    [[nodiscard]] VectorT stableNormalized(VectorT value, typename VectorT::ValueType epsilon = kEpsilonV<typename VectorT::ValueType>) noexcept {
        auto const vector_length = stableLength(value);
        return isNearlyZero(vector_length, epsilon) ? VectorT{} : value / vector_length;
    }

    template<FloatingVectorLike VectorT>
    [[nodiscard]] VectorT normalized(VectorT value, typename VectorT::ValueType epsilon = kEpsilonV<typename VectorT::ValueType>) noexcept {
        return stableNormalized(value, epsilon);
    }

    template<FloatingVectorLike VectorT>
    [[nodiscard]] std::optional<VectorT> safeNormalized(VectorT value, typename VectorT::ValueType epsilon = kEpsilonV<typename VectorT::ValueType>) noexcept {
        if (!isFinite(value)) {
            return std::nullopt;
        }

        typename VectorT::ValueType const vector_length = stableLength(value);
        if (!isFinite(vector_length) || isNearlyZero(vector_length, epsilon)) {
            return std::nullopt;
        }

        VectorT const result = value / vector_length;
        if (!isFinite(result)) {
            return std::nullopt;
        }
        return result;
    }

    template<FloatingVectorLike VectorT>
    [[nodiscard]] bool isUnit(VectorT value, typename VectorT::ValueType epsilon = kEpsilonV<typename VectorT::ValueType>) noexcept {
        using T = typename VectorT::ValueType;
        return isNearlyEqual(length(value), T{1}, epsilon);
    }

    /*
     * 计算两个非零向量的夹角，返回弧度。
     *
     *     cos(theta) = dot(A, B) / (|A| |B|)
     *     theta      = acos(cos(theta))
     *
     * 任一向量近零时夹角没有稳定定义，返回 std::nullopt。
     */
    template<FloatingVectorLike VectorT>
    [[nodiscard]] std::optional<typename VectorT::ValueType> angle(
        VectorT                     lhs,
        VectorT                     rhs,
        typename VectorT::ValueType epsilon = kEpsilonV<typename VectorT::ValueType>
    ) noexcept {
        using T = typename VectorT::ValueType;

        T const lhs_length = length(lhs);
        T const rhs_length = length(rhs);
        if (isNearlyZero(lhs_length, epsilon) || isNearlyZero(rhs_length, epsilon)) {
            return std::nullopt;
        }

        T const cosine = clamp(dot(lhs, rhs) / (lhs_length * rhs_length), T{-1}, T{1});
        return std::acos(cosine);
    }

    /*
     * 把 value 投影到 onto 所在方向上。
     *
     *     proj_onto(V) = dot(V, U) / dot(U, U) * U
     *
     * onto 近零时投影方向没有定义，返回 std::nullopt。
     */
    template<FloatingVectorLike VectorT>
    [[nodiscard]] constexpr std::optional<VectorT> project(
        VectorT                     value,
        VectorT                     onto,
        typename VectorT::ValueType epsilon = kEpsilonV<typename VectorT::ValueType>
    ) noexcept {
        auto const onto_length_squared = normSquared(onto);
        if (onto_length_squared <= epsilon * epsilon) {
            return std::nullopt;
        }
        return onto * (dot(value, onto) / onto_length_squared);
    }

    /*
     * 计算 value 相对 from 的拒绝分量，也就是去掉投影后剩下的正交分量。
     *
     *     reject_from(V) = V - proj_from(V)
     *
     * from 近零时投影方向没有定义，返回 std::nullopt。
     */
    template<FloatingVectorLike VectorT>
    [[nodiscard]] constexpr std::optional<VectorT> reject(
        VectorT                     value,
        VectorT                     from,
        typename VectorT::ValueType epsilon = kEpsilonV<typename VectorT::ValueType>
    ) noexcept {
        auto const projection = project(value, from, epsilon);
        if (!projection.has_value()) {
            return std::nullopt;
        }
        return value - *projection;
    }

    /*
     * 向量关于单位法线 normal 的镜面反射。
     *
     *     R = V - 2 dot(V, N) N
     *
     * 其中 V 是入射向量，N 是单位法线，R 是反射后的向量。
     */
    template<FloatingVectorLike VectorT>
    [[nodiscard]] constexpr std::optional<VectorT> reflect(
        VectorT                     value,
        VectorT                     normal,
        typename VectorT::ValueType epsilon = kEpsilonV<typename VectorT::ValueType>
    ) noexcept {
        using T = typename VectorT::ValueType;

        if (isNearlyZero(normal, epsilon)) {
            return std::nullopt;
        }
        return value - T{2} * dot(value, normal) * normal;
    }

    template<FloatingVectorLike VectorT>
    [[nodiscard]] constexpr VectorT radians(VectorT value) noexcept {
        VectorT result{};
        for (std::size_t index = 0; index < VectorT::kDimension; ++index) {
            result[index] = radians(value[index]);
        }
        return result;
    }

    template<FloatingVectorLike VectorT>
    [[nodiscard]] constexpr VectorT degrees(VectorT value) noexcept {
        VectorT result{};
        for (std::size_t index = 0; index < VectorT::kDimension; ++index) {
            result[index] = degrees(value[index]);
        }
        return result;
    }

    template<FloatingVectorLike VectorT>
    [[nodiscard]] constexpr bool isNearlyEqual(VectorT lhs, VectorT rhs, typename VectorT::ValueType epsilon = kEpsilonV<typename VectorT::ValueType>) noexcept {
        for (std::size_t index = 0; index < VectorT::kDimension; ++index) {
            if (!isNearlyEqual(lhs[index], rhs[index], epsilon)) {
                return false;
            }
        }
        return true;
    }

} // namespace delta::grfx::math

#endif // DELTA_GRFX_MATH_VECTOR_VEC_OPS_HPP
