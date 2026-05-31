#include "asset/gltf/gltf_node_transform.hpp"

#include "math/transform.hpp"
#include "math/vector.hpp"

#define TINYGLTF_NOEXCEPTION
#define TINYGLTF_NO_STB_IMAGE
#define TINYGLTF_NO_STB_IMAGE_WRITE
#include <optional>
#include <tiny_gltf.h>
#include <vector>

namespace delta::grfx::asset::gltf {
    namespace {

        [[nodiscard]] math::Mat3x3 linearPart(math::Mat4x4 const &matrix) noexcept {
            math::Mat3x3 result = math::Mat3x3::identity();
            for (core::usize row = 0; row < 3U; ++row) {
                for (core::usize column = 0; column < 3U; ++column) {
                    result(row, column) = matrix(row, column);
                }
            }
            return result;
        }

        [[nodiscard]] core::Result<math::Mat3x3> normalTransformFor(math::Mat4x4 const &matrix) {
            std::optional<math::Mat3x3> const inverse_linear = math::inverse(linearPart(matrix));
            if (!inverse_linear.has_value()) {
                return core::fail(core::ErrorCode::ParseError, "GLB node transform has a singular linear part.");
            }
            return math::transpose(*inverse_linear);
        }

        [[nodiscard]] math::Mat4x4 matrixFromGltfColumnMajor(std::vector<double> const &values) noexcept {
            math::Mat4x4 result = math::Mat4x4::identity();
            if (values.size() != 16U) {
                return result;
            }

            for (core::usize row = 0; row < 4U; ++row) {
                for (core::usize column = 0; column < 4U; ++column) {
                    result(row, column) = static_cast<math::Scalar>(values[column * 4U + row]);
                }
            }
            return result;
        }

        [[nodiscard]] math::Vec3 gltfTranslation(tinygltf::Node const &node) noexcept {
            if (node.translation.size() != 3U) {
                return {};
            }
            return {
                static_cast<math::Scalar>(node.translation[0]),
                static_cast<math::Scalar>(node.translation[1]),
                static_cast<math::Scalar>(node.translation[2]),
            };
        }

        [[nodiscard]] math::SO3 gltfRotation(tinygltf::Node const &node) noexcept {
            if (node.rotation.size() != 4U) {
                return math::SO3::identity();
            }
            return math::SO3::fromQuat(math::Quat{
                static_cast<math::Scalar>(node.rotation[3]),
                static_cast<math::Scalar>(node.rotation[0]),
                static_cast<math::Scalar>(node.rotation[1]),
                static_cast<math::Scalar>(node.rotation[2]),
            });
        }

        [[nodiscard]] math::Vec3 gltfScale(tinygltf::Node const &node) noexcept {
            if (node.scale.size() != 3U) {
                return {1.0F, 1.0F, 1.0F};
            }
            return {
                static_cast<math::Scalar>(node.scale[0]),
                static_cast<math::Scalar>(node.scale[1]),
                static_cast<math::Scalar>(node.scale[2]),
            };
        }

    } // namespace

    math::Mat4x4 localNodeMatrix(tinygltf::Node const &node) noexcept {
        if (node.matrix.size() == 16U) {
            return matrixFromGltfColumnMajor(node.matrix);
        }
        return math::composeTrs(gltfTranslation(node), gltfRotation(node), gltfScale(node));
    }

    core::Result<GltfNodeTransform> localNodeTransform(tinygltf::Node const &node) {
        math::Mat4x4 const               position = localNodeMatrix(node);
        core::Result<math::Mat3x3> const normal   = normalTransformFor(position);
        if (!core::ok(normal)) {
            return core::fail(normal.error());
        }
        return GltfNodeTransform{
            .position    = position,
            .normal      = *normal,
            .uses_matrix = node.matrix.size() == 16U,
        };
    }

    GltfNodeTransform combineNodeTransforms(GltfNodeTransform const &parent, GltfNodeTransform const &child) noexcept {
        return GltfNodeTransform{
            .position    = parent.position * child.position,
            .normal      = parent.normal * child.normal,
            .uses_matrix = parent.uses_matrix || child.uses_matrix,
        };
    }

} // namespace delta::grfx::asset::gltf
