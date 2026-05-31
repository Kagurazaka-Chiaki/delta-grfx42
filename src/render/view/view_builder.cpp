#include "render/view/view_builder.hpp"

#include <cmath>
#include <type_traits>
#include <variant>

#include "coordinate/ndc.hpp"

namespace delta::grfx::render {
    namespace {

        /*
         * 透视投影矩阵输出 clip-space 齐次坐标。
         *
         * 约定：
         * - view space 使用右手系，相机看向 -Z，near/far 平面分别在 z = -near / -far。
         * - 数学上使用列向量：clip = P * view_position。
         * - 第 4 行的 -1 把 -z_view 写入 w_clip。
         * - GPU 固定管线在 vertex shader 输出 gl_Position 后执行 perspective divide：
         *   ndc = clip.xyz / clip.w。
         *
         *     [ f/a   0     0   0 ]
         * P = [  0   ys*f   0   0 ]
         *     [  0    0     A   B ]
         *     [  0    0    -1   0 ]
         *
         * f = 1 / tan(fov_y / 2), a = aspect_ratio, ys = NDC Y 轴符号
         * d0 = NDC near depth, d1 = NDC far depth
         * A = (far*d1 - near*d0)/(near - far)
         * B = near*(d0 + A)
         *
         * OpenGLNdc: ys =  1, d0 = -1, d1 = 1
         * VulkanNdc: ys = -1, d0 =  0, d1 = 1
         */
        template<class NdcT>
        [[nodiscard]] math::Mat4x4 perspectiveMatrix(camera::PerspectiveProjection const &desc) noexcept {
            static_assert(
                std::is_same_v<NdcT, coordinate::OpenGLNdc> || std::is_same_v<NdcT, coordinate::VulkanNdc>,
                "Only OpenGL and Vulkan NDC projections are implemented."
            );
            math::Scalar const f = math::Scalar{1} / std::tan(desc.vertical_fov_y * math::Scalar{0.5});
            math::Scalar const y_sign =
                NdcT::kYAxis == coordinate::NdcYAxis::Down ? -math::Scalar{1} : math::Scalar{1};
            math::Scalar const near_depth = static_cast<math::Scalar>(NdcT::DepthRange::kMin);
            math::Scalar const far_depth  = static_cast<math::Scalar>(NdcT::DepthRange::kMax);
            math::Scalar const depth_a =
                (desc.far_plane * far_depth - desc.near_plane * near_depth) / (desc.near_plane - desc.far_plane);
            math::Scalar const depth_b = desc.near_plane * (near_depth + depth_a);

            math::Mat4x4 result{};
            result(0, 0) = f / desc.aspect_ratio;
            result(1, 1) = y_sign * f;
            result(2, 2) = depth_a;
            result(2, 3) = depth_b;
            result(3, 2) = -math::Scalar{1};
            return result;
        }

        /*
         * 正交投影矩阵把轴对齐的 view-space box 线性映射到 NDC。
         *
         * 约定：
         * - view space 使用右手系，相机看向 -Z，near/far 平面分别在 z = -near / -far。
         * - 数学上使用列向量：clip = P * view_position。
         * - 第 4 行保持 w_clip = 1，因此 perspective divide 不会引入随深度变化的缩放。
         *
         *     [ 1/hw     0      0   0 ]
         * P = [  0    ys/hh     0   0 ]
         *     [  0     0        A   B ]
         *     [  0     0        0   1 ]
         *
         * hh = vertical_size / 2, hw = hh * aspect_ratio, ys = NDC Y 轴符号
         * d0 = NDC near depth, d1 = NDC far depth
         * A = (d1 - d0)/(near - far)
         * B = d0 + near*A
         *
         * OpenGLNdc: ys =  1, d0 = -1, d1 = 1
         * VulkanNdc: ys = -1, d0 =  0, d1 = 1
         */
        template<class NdcT>
        [[nodiscard]] math::Mat4x4 orthographicMatrix(camera::OrthographicProjection const &desc) noexcept {
            static_assert(
                std::is_same_v<NdcT, coordinate::OpenGLNdc> || std::is_same_v<NdcT, coordinate::VulkanNdc>,
                "Only OpenGL and Vulkan NDC projections are implemented."
            );
            math::Scalar const half_height = desc.vertical_size * math::Scalar{0.5};
            math::Scalar const half_width  = half_height * desc.aspect_ratio;
            math::Scalar const y_sign =
                NdcT::kYAxis == coordinate::NdcYAxis::Down ? -math::Scalar{1} : math::Scalar{1};
            math::Scalar const near_depth = static_cast<math::Scalar>(NdcT::DepthRange::kMin);
            math::Scalar const far_depth  = static_cast<math::Scalar>(NdcT::DepthRange::kMax);
            math::Scalar const depth_a    = (far_depth - near_depth) / (desc.near_plane - desc.far_plane);
            math::Scalar const depth_b    = near_depth + desc.near_plane * depth_a;

            math::Mat4x4 result{};
            result(0, 0) = math::Scalar{1} / half_width;
            result(1, 1) = y_sign / half_height;
            result(2, 2) = depth_a;
            result(2, 3) = depth_b;
            result(3, 3) = math::Scalar{1};
            return result;
        }

    } // namespace

    template<class NdcT>
    math::Mat4x4 projectionMatrix(camera::Projection const &projection) noexcept {
        return std::visit(
            [](auto const &value) noexcept -> math::Mat4x4 {
                using ProjectionT = std::decay_t<decltype(value)>;
                if constexpr (std::is_same_v<ProjectionT, camera::PerspectiveProjection>) {
                    return perspectiveMatrix<NdcT>(value);
                } else {
                    return orthographicMatrix<NdcT>(value);
                }
            },
            projection
        );
    }

    template math::Mat4x4 projectionMatrix<coordinate::OpenGLNdc>(camera::Projection const &projection) noexcept;
    template math::Mat4x4 projectionMatrix<coordinate::VulkanNdc>(camera::Projection const &projection) noexcept;

    RenderView ViewBuilder::build(ViewBuildDesc const &desc) const noexcept {
        return RenderView{
            {
             .view            = desc.camera_to_world.inverse().toMat4(),
             .projection      = projectionMatrix<coordinate::OpenGLNdc>(desc.projection),
             .camera_position = desc.camera_to_world.translation(),
             }
        };
    }

} // namespace delta::grfx::render
