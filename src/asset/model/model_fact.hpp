#ifndef DELTA_GRFX_ASSET_MODEL_MODEL_FACT_HPP
#define DELTA_GRFX_ASSET_MODEL_MODEL_FACT_HPP

#include "asset/model/model_address.hpp"
#include "core/types.hpp"
#include "math/matrix.hpp"
#include "math/vector.hpp"

#include <optional>
#include <string>
#include <vector>

#include "image/pixel_format.hpp"

namespace delta::grfx::asset::model {

    enum class ModelPrimitiveTopology {
        Unknown,
        Points,
        Lines,
        LineLoop,
        LineStrip,
        Triangles,
        TriangleStrip,
        TriangleFan,
    };

    enum class ModelTextureColorSpace {
        Unknown,
        Srgb,
        Linear,
    };

    enum class ModelTextureFilter {
        Unknown,
        Nearest,
        Linear,
        NearestMipmapNearest,
        LinearMipmapNearest,
        NearestMipmapLinear,
        LinearMipmapLinear,
    };

    enum class ModelTextureWrap {
        Unknown,
        Repeat,
        ClampToEdge,
        MirroredRepeat,
    };

    enum class ModelAlphaMode {
        Opaque,
        Mask,
        Blend,
    };

    struct ModelSceneFact {
        ModelAddress           address;
        std::string            name;
        std::vector<core::u32> root_nodes;
    };

    struct ModelNodeFact {
        ModelAddress             address;
        std::string              name;
        std::vector<core::u32>   children;
        std::optional<core::u32> mesh;
        math::Mat4x4             local_matrix = math::Mat4x4::identity();
        bool                     uses_matrix  = false;
    };

    struct ModelMeshFact {
        ModelAddress           address;
        std::string            name;
        std::vector<core::u32> primitives;
    };

    struct ModelPrimitiveAttributeFact {
        std::string semantic;
        core::u32   accessor = 0;
    };

    struct ModelPrimitiveFact {
        ModelAddress                             address;
        ModelPrimitiveTopology                   topology = ModelPrimitiveTopology::Unknown;
        std::vector<ModelPrimitiveAttributeFact> attributes;
        std::optional<core::u32>                 indices;
        std::optional<core::u32>                 material;
    };

    struct ModelAccessorFact {
        ModelAddress address;
        core::u32    count          = 0;
        core::u32    component_type = 0;
        core::u32    type           = 0;
        bool         normalized     = false;
    };

    struct ModelMaterialFact {
        ModelAddress             address;
        std::string              name;
        math::Vec4               base_color       = {1.0F, 1.0F, 1.0F, 1.0F};
        float                    metallic_factor  = 1.0F;
        float                    roughness_factor = 1.0F;
        std::optional<core::u32> base_color_texture;
        std::optional<core::u32> metallic_roughness_texture;
        std::optional<core::u32> normal_texture;
        std::optional<core::u32> occlusion_texture;
        std::optional<core::u32> emissive_texture;
        math::Vec3               emissive_factor = {};
        ModelAlphaMode           alpha_mode      = ModelAlphaMode::Opaque;
        float                    alpha_cutoff    = 0.5F;
        bool                     double_sided    = false;
    };

    struct ModelTextureFact {
        ModelAddress             address;
        std::string              name;
        std::optional<core::u32> image;
        std::optional<core::u32> sampler;
        ModelTextureColorSpace   color_space = ModelTextureColorSpace::Unknown;
    };

    struct ModelImageFact {
        ModelAddress       address;
        std::string        name;
        std::string        mime_type;
        core::u32          width  = 0;
        core::u32          height = 0;
        image::PixelFormat format = image::PixelFormat::Unknown;
    };

    struct ModelSamplerFact {
        ModelAddress       address;
        ModelTextureFilter min_filter = ModelTextureFilter::Unknown;
        ModelTextureFilter mag_filter = ModelTextureFilter::Unknown;
        ModelTextureWrap   wrap_s     = ModelTextureWrap::Unknown;
        ModelTextureWrap   wrap_t     = ModelTextureWrap::Unknown;
    };

    struct ModelEdge {
        ModelAddress from;
        ModelAddress to;
        std::string  label;
    };

} // namespace delta::grfx::asset::model

#endif // DELTA_GRFX_ASSET_MODEL_MODEL_FACT_HPP
