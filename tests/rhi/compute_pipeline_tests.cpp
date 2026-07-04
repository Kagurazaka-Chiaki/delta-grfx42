#include "rhi/compute_pipeline.hpp"

#include <doctest/doctest.h>

namespace delta::grfx::rhi {
    namespace {

        TEST_CASE("ComputePipeline descriptor requires source") {
            CHECK_FALSE(isValidComputePipelineDesc({}));
            CHECK_FALSE(isValidComputePipelineDesc({.compute_source = ""}));
            CHECK(isValidComputePipelineDesc({.compute_source = "#version 430\nvoid main() {}\n"}));
        }

    } // namespace
} // namespace delta::grfx::rhi
