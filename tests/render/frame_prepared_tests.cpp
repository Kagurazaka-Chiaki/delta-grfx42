#include "render/core/prepared_render_frame.hpp"

#include <doctest/doctest.h>

namespace delta::grfx::render {
    namespace {

        TEST_CASE("PreparedRenderFrame starts without prepared IBL resources") {
            PreparedRenderFrame frame;

            CHECK_FALSE(frame.ibl.has_background);
            CHECK_FALSE(frame.ibl.has_diffuse_irradiance);
            CHECK_FALSE(frame.ibl.has_specular_ibl);
            CHECK(frame.ibl.background_cubemap == nullptr);
            CHECK(frame.ibl.diffuse_irradiance_cubemap == nullptr);
            CHECK(frame.ibl.specular_prefiltered_cubemap == nullptr);
            CHECK(frame.ibl.specular_brdf_lut == nullptr);
            CHECK(frame.ibl.fallback_black_cubemap == nullptr);
            CHECK(frame.ibl.fallback_brdf_lut == nullptr);
            CHECK(frame.ibl.specular_mip_count == 0U);
            CHECK(frame.ibl.state == IblPreparedState::NotReady);
            CHECK(frame.ibl.generation_id == 0U);
            CHECK(frame.ibl.update_policy.update_budget_ms == 0.0F);
            CHECK(frame.ibl.update_policy.max_faces_per_frame == 6U);
            CHECK(frame.ibl.update_policy.max_mips_per_frame == 6U);
        }

    } // namespace
} // namespace delta::grfx::render
