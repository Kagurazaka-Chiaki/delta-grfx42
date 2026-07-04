#include "render/ibl/ibl_dirty_policy.hpp"

#include <doctest/doctest.h>

#include <string>

namespace delta::grfx::render {
    namespace {

        [[nodiscard]] constexpr IblDirtyPolicyDesc cleanDesc() noexcept {
            return {
                .active_source_key    = "content://skybox/a|",
                .requested_source_key = "content://skybox/a|",
                .active_backend       = IblBackend::Gpu,
                .requested_backend    = IblBackend::Gpu,
                .active_settings      = {},
                .requested_settings   = {},
                .force_update         = false,
                .resources_ready      = true,
            };
        }

        TEST_CASE("IBL dirty policy keeps unchanged scalar-only updates clean") {
            IblDirtyPolicyDesc desc = cleanDesc();

            CHECK(classifyIblDirtyReason(desc) == IblDirtyReason::None);
            CHECK(std::string{iblDirtyReasonName(IblDirtyReason::None)} == "none");
        }

        TEST_CASE("IBL dirty policy classifies source and forced updates") {
            IblDirtyPolicyDesc initial = cleanDesc();
            initial.active_source_key  = {};
            CHECK(classifyIblDirtyReason(initial) == IblDirtyReason::Initial);

            IblDirtyPolicyDesc source_changed   = cleanDesc();
            source_changed.requested_source_key = "content://skybox/b|";
            CHECK(classifyIblDirtyReason(source_changed) == IblDirtyReason::SourceChanged);

            IblDirtyPolicyDesc forced = cleanDesc();
            forced.force_update       = true;
            CHECK(classifyIblDirtyReason(forced) == IblDirtyReason::Force);
        }

        TEST_CASE("IBL dirty policy treats procedural radiance changes as source changes") {
            IblDirtyPolicyDesc procedural_changed = cleanDesc();
            procedural_changed.active_source_key =
                "procedural:sky#radiance=morning";
            procedural_changed.requested_source_key =
                "procedural:sky#radiance=noon";

            CHECK(classifyIblDirtyReason(procedural_changed) == IblDirtyReason::SourceChanged);
        }

        TEST_CASE("IBL dirty policy classifies backend settings and missing resources") {
            IblDirtyPolicyDesc backend_changed = cleanDesc();
            backend_changed.requested_backend  = IblBackend::Cpu;
            CHECK(classifyIblDirtyReason(backend_changed) == IblDirtyReason::BackendChanged);

            IblDirtyPolicyDesc settings_changed = cleanDesc();
            settings_changed.requested_settings.specular_mip_count += 1U;
            CHECK(classifyIblDirtyReason(settings_changed) == IblDirtyReason::BakeSettingsChanged);

            IblDirtyPolicyDesc missing_resources = cleanDesc();
            missing_resources.resources_ready    = false;
            CHECK(classifyIblDirtyReason(missing_resources) == IblDirtyReason::ResourcesMissing);
        }

    } // namespace
} // namespace delta::grfx::render
