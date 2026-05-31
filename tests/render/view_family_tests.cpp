#include "render/view/render_view.hpp"
#include "render/view/view_builder.hpp"
#include "render/view/view_family.hpp"

#include <doctest/doctest.h>

namespace delta::grfx::render {
    namespace {

        TEST_CASE("view family starts empty") {
            ViewFamily family;

            CHECK(family.empty());
            CHECK(family.size() == 0U);
            CHECK(family.views().empty());
        }

        TEST_CASE("view family stores frame views in insertion order") {
            ViewFamily family;

            ViewportRect const main_viewport{
                .x      = 0,
                .y      = 0,
                .width  = 1280,
                .height = 720,
            };
            ViewportRect const preview_viewport{
                .x      = 0,
                .y      = 0,
                .width  = 512,
                .height = 512,
            };

            family.addView(ViewFamilyEntry{
                .view       = RenderView{RenderViewDesc{}},
                .viewport   = main_viewport,
                .debug_name = "Viewport",
            });
            family.addView(ViewFamilyEntry{
                .view       = RenderView{RenderViewDesc{}},
                .viewport   = preview_viewport,
                .debug_name = "Preview",
            });

            CHECK(family.size() == 2U);
            auto const views = family.views();
            CHECK(views[0].viewport.width == 1280);
            CHECK(views[0].viewport.height == 720);
            CHECK(views[0].debug_name == "Viewport");
            CHECK(views[1].viewport.width == 512);
            CHECK(views[1].viewport.height == 512);
            CHECK(views[1].debug_name == "Preview");
        }

        TEST_CASE("view family replaces frame view with matching debug name") {
            ViewFamily family;

            family.addView(ViewFamilyEntry{
                .view       = RenderView{RenderViewDesc{}},
                .viewport   = ViewportRect{.x = 0, .y = 0, .width = 640, .height = 360},
                .debug_name = "Viewport",
            });
            family.addView(ViewFamilyEntry{
                .view       = RenderView{RenderViewDesc{}},
                .viewport   = ViewportRect{.x = 0, .y = 0, .width = 1280, .height = 720},
                .debug_name = "Viewport",
            });

            CHECK(family.size() == 1U);
            auto const views = family.views();
            CHECK(views[0].viewport.width == 1280);
            CHECK(views[0].viewport.height == 720);
            CHECK(views[0].debug_name == "Viewport");
        }

        TEST_CASE("view family clear removes frame views") {
            ViewFamily family;

            family.addView(ViewFamilyEntry{
                .view       = RenderView{RenderViewDesc{}},
                .viewport   = ViewportRect{},
                .debug_name = "Viewport",
            });
            family.clear();

            CHECK(family.empty());
            CHECK(family.views().empty());
        }

    } // namespace
} // namespace delta::grfx::render
