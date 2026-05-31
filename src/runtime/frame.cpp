#include "runtime/frame.hpp"

#include "editor/editor_frame_stats.hpp"

#include <cassert>

#include "runtime/access.hpp"

namespace delta::grfx::runtime {

    RuntimeFrame::RuntimeFrame(
        RuntimeAccess          &runtime,
        float                   delta_seconds,
        EditorFrameStats const &stats
    ) noexcept
        : runtime_(&runtime)
        , delta_seconds_(delta_seconds)
        , stats_(&stats) {
    }

    RuntimeAccess &RuntimeFrame::runtime() noexcept {
        assert(runtime_ != nullptr);
        return *runtime_;
    }

    RuntimeAccess const &RuntimeFrame::runtime() const noexcept {
        assert(runtime_ != nullptr);
        return *runtime_;
    }

    float RuntimeFrame::deltaSeconds() const noexcept {
        return delta_seconds_;
    }

    EditorFrameStats const &RuntimeFrame::stats() const noexcept {
        assert(stats_ != nullptr);
        return *stats_;
    }

} // namespace delta::grfx::runtime
