#ifndef DELTA_GRFX_MATH_SCALAR_CONCEPTS_HPP
#define DELTA_GRFX_MATH_SCALAR_CONCEPTS_HPP

#include <concepts>
#include <type_traits>

namespace delta::grfx::math {

    template<typename T>
    concept ArithmeticScalarLike = std::is_arithmetic_v<std::remove_cvref_t<T>>;

    template<typename T>
    concept FloatingScalarLike = std::floating_point<std::remove_cvref_t<T>>;

    template<typename T>
    concept ScalarLike = FloatingScalarLike<T>;

} // namespace delta::grfx::math

#endif // DELTA_GRFX_MATH_SCALAR_CONCEPTS_HPP
