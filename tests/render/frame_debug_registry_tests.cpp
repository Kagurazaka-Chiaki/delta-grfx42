#include "render/debug/frame_debug_registry.hpp"

#include <doctest/doctest.h>

#include <optional>

namespace delta::grfx::render {
    namespace {

        TEST_CASE("FrameDebugRegistry publishes metadata snapshot") {
            FrameDebugRegistry registry;
            registry.beginFrame(7);

            DebugResourceId const id = registry.registerResource({
                .name   = "viewport.main.color",
                .kind   = DebugInspectableResourceKind::Texture2D,
                .format = rhi::TextureFormat::R8G8B8A8Srgb,
                .width  = 320,
                .height = 200,
                .layers = 1,
                .mips   = 1,
            });

            FrameDebugSnapshot const snapshot = registry.snapshot();
            CHECK(id == 1);
            CHECK(snapshot.frame_id == 7);
            CHECK(snapshot.resources.size() == 1U);
            CHECK(snapshot.resources[0].id == id);
            CHECK(snapshot.resources[0].name == "viewport.main.color");
            CHECK(snapshot.resources[0].kind == DebugInspectableResourceKind::Texture2D);
            CHECK(snapshot.resources[0].format == rhi::TextureFormat::R8G8B8A8Srgb);
            CHECK(snapshot.resources[0].width == 320);
            CHECK(snapshot.resources[0].height == 200);
        }

        TEST_CASE("FrameDebugRegistry resets per frame") {
            FrameDebugRegistry registry;
            registry.beginFrame(1);
            (void) registry.registerResource({.name = "viewport.main.color"});
            (void) registry.registerTextureResource(
                {
                    .name   = "viewport.main.depth",
                    .kind   = DebugInspectableResourceKind::Texture2D,
                    .layers = 1,
                    .mips   = 1
            },
                {
                    .texture      = {.texture_id = 9, .extent = {.width = 10, .height = 10}},
                    .texture_cube = {},
                }
            );

            registry.beginFrame(2);

            FrameDebugSnapshot const snapshot = registry.snapshot();
            CHECK(snapshot.frame_id == 2);
            CHECK(snapshot.resources.empty());
            CHECK(registry.registerResource({.name = "viewport.main.depth"}) == 1);
            CHECK_FALSE(registry.resolveTextureView({.resource_id = 2}).has_value());
        }

        TEST_CASE("FrameDebugRegistry resolves render-side texture refs without exposing handles in snapshot") {
            FrameDebugRegistry registry;
            registry.beginFrame(3);

            DebugResourceId const id = registry.registerTextureResource(
                {
                    .name   = "viewport.main.depth",
                    .kind   = DebugInspectableResourceKind::Texture2D,
                    .format = rhi::TextureFormat::D24Unorm,
                    .width  = 64,
                    .height = 32,
                    .layers = 1,
                    .mips   = 1,
            },
                {
                    .texture      = {.texture_id = 42, .extent = {.width = 64, .height = 32}, .format = rhi::TextureFormat::D24Unorm},
                    .texture_cube = {},
                }
            );

            FrameDebugSnapshot const snapshot = registry.snapshot();
            CHECK(snapshot.resources.size() == 1U);
            CHECK(snapshot.resources[0].id == id);
            CHECK(snapshot.resources[0].format == rhi::TextureFormat::D24Unorm);

            std::optional<ResolvedDebugTextureView> const resolved = registry.resolveTextureView({
                .resource_id = id,
                .mode        = DebugTextureViewMode::Depth,
            });
            CHECK(resolved.has_value());
            if (!resolved.has_value()) {
                return;
            }
            CHECK(resolved->desc.id == id);
            CHECK(resolved->resource.texture.texture_id == 42);
            CHECK(resolved->mode == DebugTextureViewMode::Depth);
        }

        TEST_CASE("FrameDebugRegistry resolves render-side cubemap texture refs") {
            FrameDebugRegistry registry;
            registry.beginFrame(5);

            DebugResourceId const id = registry.registerTextureResource(
                {
                    .name   = "ibl.black_fallback_cubemap",
                    .kind   = DebugInspectableResourceKind::TextureCube,
                    .format = rhi::TextureFormat::R8G8B8A8Srgb,
                    .width  = 1,
                    .height = 1,
                    .layers = 6,
                    .mips   = 1,
            },
                {
                    .texture = {},
                    .texture_cube =
                        {
                            .texture_id = 77,
                            .extent     = {.width = 1, .height = 1},
                            .format     = rhi::TextureFormat::R8G8B8A8Srgb,
                        },
                }
            );

            FrameDebugSnapshot const snapshot = registry.snapshot();
            CHECK(snapshot.resources.size() == 1U);
            CHECK(snapshot.resources[0].id == id);

            std::optional<ResolvedDebugTextureView> const resolved = registry.resolveTextureView({
                .resource_id = id,
                .mode        = DebugTextureViewMode::Rgb,
                .face        = CubemapFace::NegativeZ,
            });
            CHECK(resolved.has_value());
            if (!resolved.has_value()) {
                return;
            }
            CHECK(resolved->resource.texture_cube.texture_id == 77);
            CHECK(resolved->face == CubemapFace::NegativeZ);
            CHECK_FALSE(registry.resolveTextureView({.resource_id = id, .layer = 6}).has_value());
            CHECK_FALSE(registry.resolveTextureView({.resource_id = id, .mip = 1}).has_value());
        }

        TEST_CASE("FrameDebugRegistry rejects invalid texture view requests") {
            FrameDebugRegistry registry;
            registry.beginFrame(4);

            DebugResourceId const texture_id = registry.registerTextureResource(
                {
                    .name   = "viewport.main.color",
                    .kind   = DebugInspectableResourceKind::Texture2D,
                    .layers = 1,
                    .mips   = 1
            },
                {
                    .texture      = {.texture_id = 11, .extent = {.width = 16, .height = 16}},
                    .texture_cube = {},
                }
            );
            DebugResourceId const buffer_id = registry.registerResource({
                .name   = "debug.buffer",
                .kind   = DebugInspectableResourceKind::Buffer,
                .layers = 1,
                .mips   = 1,
            });

            CHECK_FALSE(registry.resolveTextureView({.resource_id = 999}).has_value());
            CHECK_FALSE(registry.resolveTextureView({.resource_id = buffer_id}).has_value());
            CHECK_FALSE(registry.resolveTextureView({.resource_id = texture_id, .mip = 1}).has_value());
            CHECK_FALSE(registry.resolveTextureView({.resource_id = texture_id, .layer = 1}).has_value());
        }

        TEST_CASE("FrameDebugRegistry rejects mismatched texture refs") {
            FrameDebugRegistry registry;
            registry.beginFrame(6);

            DebugResourceId const cube_id = registry.registerTextureResource(
                {
                    .name   = "ibl.background_cubemap",
                    .kind   = DebugInspectableResourceKind::TextureCube,
                    .layers = 6,
                    .mips   = 1,
            },
                {
                    .texture      = {.texture_id = 99, .extent = {.width = 16, .height = 16}},
                    .texture_cube = {},
                }
            );

            CHECK_FALSE(registry.resolveTextureView({.resource_id = cube_id}).has_value());
        }

        TEST_CASE("FrameDebugRegistry resolves valid mip requests for multi-mip textures") {
            FrameDebugRegistry registry;
            registry.beginFrame(8);

            DebugResourceId const texture_id = registry.registerTextureResource(
                {
                    .name   = "ibl.specular_prefiltered_cubemap",
                    .kind   = DebugInspectableResourceKind::TextureCube,
                    .format = rhi::TextureFormat::R16G16B16A16Float,
                    .width  = 32,
                    .height = 32,
                    .layers = 6,
                    .mips   = 4,
            },
                {
                    .texture = {},
                    .texture_cube =
                        {
                            .texture_id = 123,
                            .extent     = {.width = 32, .height = 32},
                            .format     = rhi::TextureFormat::R16G16B16A16Float,
                            .mip_count  = 4,
                        },
                }
            );

            CHECK(registry.resolveTextureView({.resource_id = texture_id, .mip = 3}).has_value());
            CHECK_FALSE(registry.resolveTextureView({.resource_id = texture_id, .mip = 4}).has_value());
        }

    } // namespace
} // namespace delta::grfx::render
