#ifndef DELTA_GRFX_RHI_TYPES_HPP
#define DELTA_GRFX_RHI_TYPES_HPP

#include "core/types.hpp"

namespace delta::grfx::rhi {

    struct Extent2D {
        core::i32 width  = 0;
        core::i32 height = 0;
    };

    [[nodiscard]] constexpr bool isValidExtent(Extent2D extent) noexcept {
        return extent.width > 0 && extent.height > 0;
    }

    struct ClearColor {
        core::f32 red   = 0.0F;
        core::f32 green = 0.0F;
        core::f32 blue  = 0.0F;
        core::f32 alpha = 1.0F;
    };

    enum class VertexFormat {
        Float2,
        Float3,
        Float4,
    };

    struct VertexAttributeDesc {
        core::u32    location = 0;
        VertexFormat format   = VertexFormat::Float3;
        core::usize  offset   = 0;
    };

    enum class PrimitiveTopology {
        TriangleList,
        LineList,
    };

    enum class DepthCompareOp {
        Less,
        LessEqual,
        Always,
    };

    struct DepthState {
        bool           test_enabled  = false;
        bool           write_enabled = true;
        DepthCompareOp compare_op    = DepthCompareOp::Less;
    };

    enum class RasterFillMode {
        Solid,
        Wireframe,
    };

    enum class CullMode {
        None,
        Back,
        Front,
    };

    enum class FrontFace {
        CounterClockwise,
        Clockwise,
    };

    struct RasterState {
        RasterFillMode fill_mode  = RasterFillMode::Solid;
        CullMode       cull_mode  = CullMode::None;
        FrontFace      front_face = FrontFace::CounterClockwise;
    };

} // namespace delta::grfx::rhi

#endif // DELTA_GRFX_RHI_TYPES_HPP
