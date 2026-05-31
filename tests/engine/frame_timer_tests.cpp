#include "engine/frame_timer.hpp"

#include <doctest/doctest.h>

#include <cmath>

TEST_CASE("FrameTimer reset initializes non-negative timing state") {
    delta::grfx::FrameTimer timer;

    timer.reset();

    CHECK(timer.elapsedSeconds() >= 0.0F);
    CHECK(timer.deltaSeconds() == 0.0F);
    CHECK(timer.rawDeltaSeconds() == 0.0F);
    CHECK(timer.instantaneousFps() == 0.0F);
    CHECK(timer.smoothedFps() == 0.0F);
}

TEST_CASE("FrameTimer first tick preserves zero delta") {
    delta::grfx::FrameTimer timer;

    CHECK(timer.tick() == 0.0F);
    CHECK(timer.deltaSeconds() == 0.0F);
    CHECK(timer.rawDeltaSeconds() == 0.0F);
    CHECK(timer.instantaneousFps() == 0.0F);
    CHECK(timer.smoothedFps() == 0.0F);
}

TEST_CASE("FrameTimer later ticks expose finite frame metrics") {
    delta::grfx::FrameTimer timer;

    (void) timer.tick();
    (void) timer.tick();

    CHECK(timer.rawDeltaSeconds() >= 0.0F);
    CHECK(timer.deltaSeconds() >= 0.0F);
    CHECK(std::isfinite(timer.instantaneousFps()));
    CHECK(std::isfinite(timer.smoothedFrameSeconds()));
    CHECK(std::isfinite(timer.smoothedFps()));
}
