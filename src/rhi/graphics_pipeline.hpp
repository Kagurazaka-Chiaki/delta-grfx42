#ifndef DELTA_GRFX_RHI_GRAPHICS_PIPELINE_HPP
#define DELTA_GRFX_RHI_GRAPHICS_PIPELINE_HPP

#include "core/result.hpp"
#include "core/types.hpp"
#include "math/matrix.hpp"
#include "math/vector.hpp"
#include "rhi/types.hpp"
#include "shader/binding_layout.hpp"

namespace delta::grfx::rhi {

    struct GraphicsPipelineDesc {
        char const                           *vertex_source   = nullptr;
        char const                           *fragment_source = nullptr;
        PrimitiveTopology                     topology        = PrimitiveTopology::TriangleList;
        DepthState                            depth_state;
        RasterState                           raster_state;
        shader::OpenGLShaderBindingMap const *opengl_binding_map = nullptr;
    };

    class ResourceSet;

    class GraphicsPipeline {
      public:
        GraphicsPipeline()                                    = default;
        GraphicsPipeline(GraphicsPipeline const &)            = delete;
        GraphicsPipeline &operator=(GraphicsPipeline const &) = delete;
        GraphicsPipeline(GraphicsPipeline &&)                 = delete;
        GraphicsPipeline &operator=(GraphicsPipeline &&)      = delete;
        ~GraphicsPipeline();

        core::Status create(GraphicsPipelineDesc const &desc);
        void         destroy();
        void         swap(GraphicsPipeline &other) noexcept;

        void         bind();
        void         unbind();
        bool         bindUniformBlock(char const *block_name, core::u32 binding_slot);
        void         setMat4(char const *name, math::Mat4x4 const &value);
        void         setVec4(char const *name, math::Vec4 const &value);
        void         setInt(char const *name, int value);
        core::Status bindResourceSet(ResourceSet const &resource_set) const;

        bool isValid() const;

      private:
        core::u32                      program_  = 0;
        PrimitiveTopology              topology_ = PrimitiveTopology::TriangleList;
        DepthState                     depth_state_;
        RasterState                    raster_state_;
        shader::OpenGLShaderBindingMap binding_map_;
        bool                           was_depth_test_enabled_   = false;
        bool                           was_cull_face_enabled_    = false;
        bool                           previous_depth_mask_      = true;
        core::i32                      previous_depth_func_      = 0;
        core::i32                      previous_polygon_mode_[2] = {};
        core::i32                      previous_cull_face_mode_  = 0;
        core::i32                      previous_front_face_      = 0;
    };

} // namespace delta::grfx::rhi

#endif // DELTA_GRFX_RHI_GRAPHICS_PIPELINE_HPP
