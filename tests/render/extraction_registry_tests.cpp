#include "math/matrix.hpp"
#include "render/core/render_frame_data.hpp"
#include "render/extract/registry.hpp"
#include "render/item/static_mesh_item.hpp"
#include "scene/world.hpp"

#include <doctest/doctest.h>

namespace delta::grfx::render {
    namespace {

        void appendStaticMesh(scene::World const &, RenderFrameData &frame_data) {
            frame_data.static_meshes.push_back(StaticMeshRenderItem{
                .local_to_world     = math::Mat4x4::identity(),
                .geometry_source    = StaticMeshGeometrySourceKind::StaticMeshAsset,
                .mesh               = {},
                .mesh_product       = {},
                .material           = {},
                .material_overrides = {},
            });
        }

        void setAmbient(scene::World const &, RenderFrameData &frame_data) {
            frame_data.environment.diffuse_intensity = 0.75F;
        }

        TEST_CASE("render extraction registry stores named extractors in order") {
            RenderExtractionRegistry registry;

            registry.add("static_mesh", appendStaticMesh);
            registry.add("ambient", setAmbient);

            std::span<RenderExtractorDesc const> const extractors = registry.extractors();
            CHECK(extractors.size() == 2U);
            if (extractors.size() != 2U) {
                return;
            }
            CHECK(extractors[0].name == "static_mesh");
            CHECK(extractors[0].extract == appendStaticMesh);
            CHECK(extractors[1].name == "ambient");
            CHECK(extractors[1].extract == setAmbient);
        }

        TEST_CASE("render extraction registry ignores null extractors") {
            RenderExtractionRegistry registry;

            registry.add("missing", nullptr);

            CHECK(registry.extractors().empty());
        }

        TEST_CASE("render extraction registry extracts into caller-owned frame data") {
            scene::World             world;
            RenderFrameData          frame_data;
            RenderExtractionRegistry registry;
            registry.add("static_mesh", appendStaticMesh);
            registry.add("ambient", setAmbient);

            registry.extractAll(world, frame_data);

            CHECK(frame_data.static_meshes.size() == 1U);
            CHECK(frame_data.environment.diffuse_intensity == 0.75F);
        }

    } // namespace
} // namespace delta::grfx::render
