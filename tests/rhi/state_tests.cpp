#include "rhi/types.hpp"

#include <doctest/doctest.h>

namespace delta::grfx::rhi {
    namespace {

        TEST_CASE("RHI explicit state defaults are conservative and backend-neutral") {
            DepthState const depth;
            CHECK_FALSE(depth.test_enabled);
            CHECK(depth.write_enabled);
            CHECK(depth.compare_op == DepthCompareOp::Less);

            RasterState const raster;
            CHECK(raster.fill_mode == RasterFillMode::Solid);
            CHECK(raster.cull_mode == CullMode::None);
            CHECK(raster.front_face == FrontFace::CounterClockwise);
        }

    } // namespace
} // namespace delta::grfx::rhi
