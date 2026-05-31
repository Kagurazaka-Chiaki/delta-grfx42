#ifndef DELTA_GRFX_CAMERA_REFLECTION_HPP
#define DELTA_GRFX_CAMERA_REFLECTION_HPP

#include "camera/projection.hpp"
#include "core/reflection.hpp"

#include <string_view>

template<>
struct delta::grfx::core::TypeTraits<delta::grfx::camera::PerspectiveProjection> {
    static constexpr std::string_view kName = "delta.grfx.camera.PerspectiveProjection";

    static inline auto const kFields = fieldList(
        memberField<&delta::grfx::camera::PerspectiveProjection::vertical_fov_y>("vertical_fov_y"),
        memberField<&delta::grfx::camera::PerspectiveProjection::aspect_ratio>("aspect_ratio"),
        memberField<&delta::grfx::camera::PerspectiveProjection::near_plane>("near_plane"),
        memberField<&delta::grfx::camera::PerspectiveProjection::far_plane>("far_plane")
    );
};

template<>
struct delta::grfx::core::TypeTraits<delta::grfx::camera::OrthographicProjection> {
    static constexpr std::string_view kName = "delta.grfx.camera.OrthographicProjection";

    static inline auto const kFields = fieldList(
        memberField<&delta::grfx::camera::OrthographicProjection::vertical_size>("vertical_size"),
        memberField<&delta::grfx::camera::OrthographicProjection::aspect_ratio>("aspect_ratio"),
        memberField<&delta::grfx::camera::OrthographicProjection::near_plane>("near_plane"),
        memberField<&delta::grfx::camera::OrthographicProjection::far_plane>("far_plane")
    );
};

template<>
struct delta::grfx::core::TypeTraits<delta::grfx::camera::Projection> {
    static constexpr std::string_view kName = "delta.grfx.camera.Projection";
};

#endif // DELTA_GRFX_CAMERA_REFLECTION_HPP
