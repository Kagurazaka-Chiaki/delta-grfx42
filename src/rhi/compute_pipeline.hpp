#ifndef DELTA_GRFX_RHI_COMPUTE_PIPELINE_HPP
#define DELTA_GRFX_RHI_COMPUTE_PIPELINE_HPP

#include "core/result.hpp"
#include "core/types.hpp"

namespace delta::grfx::rhi {

    struct ComputePipelineDesc {
        char const *compute_source = nullptr;
    };

    [[nodiscard]] constexpr bool isValidComputePipelineDesc(ComputePipelineDesc const &desc) noexcept {
        return desc.compute_source != nullptr && desc.compute_source[0] != '\0';
    }

    class ComputePipeline {
      public:
        ComputePipeline()                                   = default;
        ComputePipeline(ComputePipeline const &)            = delete;
        ComputePipeline &operator=(ComputePipeline const &) = delete;
        ComputePipeline(ComputePipeline &&)                 = delete;
        ComputePipeline &operator=(ComputePipeline &&)      = delete;
        ~ComputePipeline();

        [[nodiscard]] core::Status create(ComputePipelineDesc const &desc);
        void                       destroy();

        void dispatch(core::u32 groups_x, core::u32 groups_y, core::u32 groups_z) const;
        void setInt(char const *name, int value) const;

        [[nodiscard]] bool isValid() const noexcept;

      private:
        core::u32 program_ = 0;
    };

    void memoryBarrierForTextureFetch();

} // namespace delta::grfx::rhi

#endif // DELTA_GRFX_RHI_COMPUTE_PIPELINE_HPP
