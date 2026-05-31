#include "math/complex.hpp"
#include "math/lie.hpp"
#include "math/linalg.hpp"
#include "math/matrix.hpp"
#include "math/quaternion.hpp"
#include "math/vector.hpp"

#include <cstddef>
#include <iomanip>
#include <iostream>

namespace delta::grfx::math {
    namespace {

        template<class T, std::size_t Dimension>
        void writeVec(char const *name, Vec<T, Dimension> value) {
            std::cout << name;
            for (std::size_t index = 0; index < Dimension; ++index) {
                std::cout << ' ' << value[index];
            }
            std::cout << '\n';
        }

        template<class T, std::size_t Rows, std::size_t Cols>
        void writeMat(char const *name, Mat<T, Rows, Cols> value) {
            std::cout << name;
            for (std::size_t row = 0; row < Rows; ++row) {
                for (std::size_t col = 0; col < Cols; ++col) {
                    std::cout << ' ' << value(row, col);
                }
            }
            std::cout << '\n';
        }

        template<class T>
        void writeComplex(char const *name, ComplexT<T> value) {
            std::cout << name << ' ' << value.real << ' ' << value.imag << '\n';
        }

        template<class T>
        void writeQuat(char const *name, QuatT<T> value) {
            std::cout << name << ' ' << value.w << ' ' << value.x << ' ' << value.y << ' ' << value.z << '\n';
        }

    } // namespace
} // namespace delta::grfx::math

int main() {
    using namespace delta::grfx::math;

    std::cout << std::setprecision(17);

    std::cout << "scalar_radians " << radians(135.0) << '\n';
    std::cout << "scalar_degrees " << degrees(1.25) << '\n';

    Vec3d const vec_a{1.25, -2.0, 3.5};
    Vec3d const vec_b{-4.0, 0.5, 2.0};
    std::cout << "vector_dot " << dot(vec_a, vec_b) << '\n';
    std::cout << "vector_length " << length(vec_a) << '\n';
    writeVec("vector_cross", cross(vec_a, vec_b));
    writeVec("vector_normalized", normalized(vec_a));
    writeVec("vector_stable_normalized_large", stableNormalized(Vec3d{1.0e200, -1.0e200, 1.0e200}));
    std::cout << "vector_stable_length_large " << stableLength(Vec3d{1.0e200, -1.0e200, 1.0e200}) << '\n';
    std::cout << "vector_stable_length_tiny " << stableLength(Vec3d{1.0e-200, -1.0e-200, 1.0e-200}) << '\n';

    Mat3x3d const matrix = {
        { 2.0, -1.0,  0.5},
        { 0.0,  3.0, -2.0},
        {-1.0,  4.0,  1.0},
    };
    Mat3x3d const matrix_rhs = {
        {1.5, 0.0, 2.0},
        {0.5, 2.0, 0.0},
        {0.0, 1.0, 1.0},
    };
    std::cout << "matrix_det " << determinant(matrix) << '\n';
    writeMat("matrix_product", matrix * matrix_rhs);
    std::cout << "matrix_stable_frobenius_large " << stableFrobeniusNorm(Mat3x3d{
                                                         { 1.0e200, -2.0e200,  3.0e200},
                                                         {-4.0e200,  5.0e200, -6.0e200},
                                                         { 7.0e200, -8.0e200,  9.0e200},
    })
              << '\n';
    if (std::optional<Mat3x3d> const inverted = inverse(matrix); inverted.has_value()) {
        writeMat("matrix_inverse", *inverted);
    }

    Complexd const complex_value{3.0, -4.0};
    writeComplex("complex_conjugate_product", complex_value * conjugate(complex_value));
    std::cout << "complex_modulus " << modulus(complex_value) << '\n';
    writeComplex("complex_normalized", normalized(complex_value));
    std::cout << "complex_stable_modulus_large " << stableModulus(Complexd{3.0e200, -4.0e200}) << '\n';

    Quatd const quat = fromAxisAngle(Vec3d{1.0, 2.0, -1.0}, 0.73);
    writeQuat("quat_inverse_product", quat * inverse(quat));
    writeVec("quat_rotated", rotate(quat, vec_a));
    writeMat("quat_matrix", toMat3(quat));
    std::cout << "quat_stable_length_large " << stableLength(Quatd{1.0e200, -2.0e200, 3.0e200, -4.0e200}) << '\n';

    SO3d const so3 = SO3d::exp(Vec3d{0.3, -0.2, 0.4});
    writeVec("so3_log", so3.log());
    writeMat("so3_matrix", so3.toMat3());

    SE3d::TangentType const se3_tangent{0.1, -0.2, 0.3, 2.0, -1.0, 0.5};
    SE3d const              se3 = SE3d::exp(se3_tangent);
    writeVec("se3_log", se3.log());
    writeMat("se3_matrix", se3.toMat4());
    writeVec("se3_point", se3.transformPoint(vec_a));
    writeVec("se3_vector", se3.transformVector(vec_a));

    Mat3x3d const svd_matrix = {
        { 3.0,  1.0, -2.0},
        { 0.5, -4.0,  2.0},
        {-1.0, 0.25,  5.0},
    };
    Svd3x3<double> const decomposition = svd(svd_matrix);
    writeVec("svd_singular_values", decomposition.singular_values);
    writeMat("svd_reconstruction", decomposition.u * singularValueMatrix(decomposition) * decomposition.v_t);
    writeMat("svd_u_orthogonality", transpose(decomposition.u) * decomposition.u);
    writeMat("svd_v_orthogonality", decomposition.v_t * transpose(decomposition.v_t));

    Polar3x3<double> const polar = polarDecomposition(svd_matrix);
    writeMat("polar_orthogonal", polar.orthogonal);
    writeMat("polar_symmetric", polar.symmetric);
    writeMat("polar_reconstruction", polar.orthogonal * polar.symmetric);

    return 0;
}
