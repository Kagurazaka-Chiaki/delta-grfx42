#ifndef DELTA_GRFX_ENGINE_FRAME_TIMER_HPP
#define DELTA_GRFX_ENGINE_FRAME_TIMER_HPP

#include <chrono>

namespace delta::grfx {

    class FrameTimer {
      public:
        void  reset();
        float tick();

        [[nodiscard]] float deltaSeconds() const;
        [[nodiscard]] float rawDeltaSeconds() const;
        [[nodiscard]] float elapsedSeconds() const;
        [[nodiscard]] float instantaneousFps() const;
        [[nodiscard]] float smoothedFrameSeconds() const;
        [[nodiscard]] float smoothedFps() const;

      private:
        using Clock = std::chrono::steady_clock;

        Clock::time_point start_time_{};
        Clock::time_point last_tick_time_{};
        float             delta_seconds_           = 0.0F;
        float             raw_delta_seconds_       = 0.0F;
        float             smoothed_frame_seconds_  = 0.0F;
        bool              has_previous_tick_       = false;
        bool              has_smoothed_frame_time_ = false;
    };

} // namespace delta::grfx

#endif // DELTA_GRFX_ENGINE_FRAME_TIMER_HPP
