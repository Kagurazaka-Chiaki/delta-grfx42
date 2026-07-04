#ifndef DELTA_GRFX_RENDER_IBL_IBL_DIRTY_POLICY_HPP
#define DELTA_GRFX_RENDER_IBL_IBL_DIRTY_POLICY_HPP

#include "core/types.hpp"
#include "render/core/debug_options.hpp"

#include <string_view>

namespace delta::grfx::render {

    struct IblBakeSettings {
        core::u32 diffuse_size          = 16;
        core::u32 diffuse_sample_count  = 64;
        core::u32 specular_base_size    = 128;
        core::u32 specular_mip_count    = 6;
        core::u32 specular_sample_count = 128;

        [[nodiscard]] bool operator==(IblBakeSettings const &) const = default;
    };

    enum class IblDirtyReason {
        None,
        Initial,
        Force,
        SourceChanged,
        BackendChanged,
        BakeSettingsChanged,
        ResourcesMissing,
    };

    struct IblDirtyPolicyDesc {
        std::string_view active_source_key;
        std::string_view requested_source_key;
        IblBackend       active_backend    = IblBackend::Cpu;
        IblBackend       requested_backend = IblBackend::Cpu;
        IblBakeSettings  active_settings;
        IblBakeSettings  requested_settings;
        bool             force_update    = false;
        bool             resources_ready = false;
    };

    [[nodiscard]] constexpr IblDirtyReason classifyIblDirtyReason(IblDirtyPolicyDesc const &desc) noexcept {
        if (desc.force_update) {
            return IblDirtyReason::Force;
        }
        if (desc.active_source_key.empty()) {
            return IblDirtyReason::Initial;
        }
        if (desc.active_source_key != desc.requested_source_key) {
            return IblDirtyReason::SourceChanged;
        }
        if (desc.active_backend != desc.requested_backend) {
            return IblDirtyReason::BackendChanged;
        }
        if (desc.active_settings != desc.requested_settings) {
            return IblDirtyReason::BakeSettingsChanged;
        }
        if (!desc.resources_ready) {
            return IblDirtyReason::ResourcesMissing;
        }
        return IblDirtyReason::None;
    }

    [[nodiscard]] constexpr char const *iblDirtyReasonName(IblDirtyReason reason) noexcept {
        switch (reason) {
            case IblDirtyReason::None:
                return "none";
            case IblDirtyReason::Initial:
                return "initial";
            case IblDirtyReason::Force:
                return "force";
            case IblDirtyReason::SourceChanged:
                return "source-changed";
            case IblDirtyReason::BackendChanged:
                return "backend-changed";
            case IblDirtyReason::BakeSettingsChanged:
                return "bake-settings-changed";
            case IblDirtyReason::ResourcesMissing:
                return "resources-missing";
        }

        return "unknown";
    }

} // namespace delta::grfx::render

#endif // DELTA_GRFX_RENDER_IBL_IBL_DIRTY_POLICY_HPP
