#ifndef DELTA_GRFX_RENDER_PIPELINE_STATIC_MESH_PROGRAM_HPP
#define DELTA_GRFX_RENDER_PIPELINE_STATIC_MESH_PROGRAM_HPP

#include "core/result.hpp"
#include "render/pipeline/static_mesh_shaders.hpp"
#include "rhi/graphics_pipeline.hpp"

namespace delta::grfx::render {

    [[nodiscard]] core::Status createStaticMeshPipelineProgram(
        StaticMeshShaderSources const &sources,
        rhi::GraphicsPipeline         &pipeline,
        rhi::RasterState               raster_state = {}
    );

} // namespace delta::grfx::render

#endif // DELTA_GRFX_RENDER_PIPELINE_STATIC_MESH_PROGRAM_HPP
