#include "core/logger.hpp"

#include <doctest/doctest.h>

namespace delta::grfx {
    namespace {

        TEST_CASE("logger macros are callable") {
            DELTA_GRFX_LOG_TRACE("logger trace smoke test {}", 1);
            DELTA_GRFX_LOG_DEBUG("logger debug smoke test {}", 2);
            DELTA_GRFX_LOG_INFO("logger info smoke test {}", 3);
            DELTA_GRFX_LOG_WARN("logger warn smoke test {}", 4);
            DELTA_GRFX_LOG_ERROR("logger error smoke test {}", 5);
            DELTA_GRFX_LOG_CRITICAL("logger critical smoke test {}", 6);

            CHECK(true);
        }

    } // namespace
} // namespace delta::grfx
