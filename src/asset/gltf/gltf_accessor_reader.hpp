#ifndef DELTA_GRFX_ASSET_GLTF_GLTF_ACCESSOR_READER_HPP
#define DELTA_GRFX_ASSET_GLTF_GLTF_ACCESSOR_READER_HPP

#include "core/result.hpp"
#include "core/types.hpp"
#include "math/vector.hpp"

#include <cstddef>

namespace tinygltf {
    class Model;
}

namespace delta::grfx::asset::gltf {

    struct GltfAccessorView {
        unsigned char const *data            = nullptr;
        core::usize          count           = 0;
        core::usize          byte_stride     = 0;
        core::usize          component_size  = 0;
        core::usize          component_count = 0;
        int                  component_type  = 0;
        int                  type            = 0;
        bool                 normalized      = false;
    };

    [[nodiscard]] core::Result<GltfAccessorView> makeAccessorView(
        tinygltf::Model const &model,
        int                    accessor_index
    );

    [[nodiscard]] core::Result<core::u32>  readAccessorIndex(GltfAccessorView const &view, core::usize element);
    [[nodiscard]] core::Result<float>      readAccessorScalar(GltfAccessorView const &view, core::usize element);
    [[nodiscard]] core::Result<math::Vec2> readAccessorVec2(GltfAccessorView const &view, core::usize element);
    [[nodiscard]] core::Result<math::Vec3> readAccessorVec3(GltfAccessorView const &view, core::usize element);
    [[nodiscard]] core::Result<math::Vec4> readAccessorVec4(GltfAccessorView const &view, core::usize element);

} // namespace delta::grfx::asset::gltf

#endif // DELTA_GRFX_ASSET_GLTF_GLTF_ACCESSOR_READER_HPP
