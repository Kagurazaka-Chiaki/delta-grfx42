#ifndef DELTA_GRFX_RUNTIME_FRAME_HPP
#define DELTA_GRFX_RUNTIME_FRAME_HPP

#include <functional>

namespace delta::grfx {
    struct EditorFrameStats;
}

namespace delta::grfx::runtime {

    class RuntimeAccess;

    class RuntimeFrame {
      public:
        RuntimeFrame(RuntimeAccess &runtime, float delta_seconds, EditorFrameStats const &stats) noexcept;

        [[nodiscard]] RuntimeAccess          &runtime() noexcept;
        [[nodiscard]] RuntimeAccess const    &runtime() const noexcept;
        [[nodiscard]] float                   deltaSeconds() const noexcept;
        [[nodiscard]] EditorFrameStats const &stats() const noexcept;

      private:
        RuntimeAccess          *runtime_       = nullptr;
        float                   delta_seconds_ = 0.0F;
        EditorFrameStats const *stats_         = nullptr;
    };

    using RuntimeFrameCallback = std::function<void(RuntimeFrame &)>;

} // namespace delta::grfx::runtime

#endif // DELTA_GRFX_RUNTIME_FRAME_HPP
