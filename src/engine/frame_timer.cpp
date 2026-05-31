#include "engine/frame_timer.hpp"

#include <algorithm>
#include <chrono>
#include <limits>

namespace delta::grfx {

    namespace {

        constexpr float kMinDeltaSeconds = 1.0F / 480.0F;
        constexpr float kMaxDeltaSeconds = 0.25F;
        constexpr float kSmoothingAlpha  = 0.1F;
        constexpr float kMinFpsDelta     = std::numeric_limits<float>::epsilon();

    } // namespace

    void FrameTimer::reset() {
        start_time_              = Clock::now();
        last_tick_time_          = start_time_;
        delta_seconds_           = 0.0F;
        raw_delta_seconds_       = 0.0F;
        smoothed_frame_seconds_  = 0.0F;
        has_previous_tick_       = false;
        has_smoothed_frame_time_ = false;
    }

    float FrameTimer::tick() {
        Clock::time_point const now = Clock::now();

        if (!has_previous_tick_) {
            start_time_              = now;
            last_tick_time_          = now;
            has_previous_tick_       = true;
            delta_seconds_           = 0.0F;
            raw_delta_seconds_       = 0.0F;
            smoothed_frame_seconds_  = 0.0F;
            has_smoothed_frame_time_ = false;
            return delta_seconds_;
        }

        raw_delta_seconds_ = std::chrono::duration<float>(now - last_tick_time_).count();
        last_tick_time_    = now;

        // 实时计算法用于调试真实瞬时帧耗时；传给 update 的 dt 使用 clamp 后的值更稳。
        delta_seconds_ = std::clamp(raw_delta_seconds_, kMinDeltaSeconds, kMaxDeltaSeconds);

        // 平均采样法用于展示 FPS / 帧时间趋势，不直接驱动 simulation。
        if (!has_smoothed_frame_time_) {
            smoothed_frame_seconds_  = delta_seconds_;
            has_smoothed_frame_time_ = true;
        } else {
            smoothed_frame_seconds_ =
                smoothed_frame_seconds_ * (1.0F - kSmoothingAlpha) + delta_seconds_ * kSmoothingAlpha;
        }

        return delta_seconds_;
    }

    float FrameTimer::deltaSeconds() const {
        return delta_seconds_;
    }

    float FrameTimer::rawDeltaSeconds() const {
        return raw_delta_seconds_;
    }

    float FrameTimer::elapsedSeconds() const {
        if (start_time_ == Clock::time_point{}) {
            return 0.0F;
        }

        return std::chrono::duration<float>(Clock::now() - start_time_).count();
    }

    float FrameTimer::instantaneousFps() const {
        if (raw_delta_seconds_ <= kMinFpsDelta) {
            return 0.0F;
        }

        return 1.0F / raw_delta_seconds_;
    }

    float FrameTimer::smoothedFrameSeconds() const {
        return smoothed_frame_seconds_;
    }

    float FrameTimer::smoothedFps() const {
        if (smoothed_frame_seconds_ <= kMinFpsDelta) {
            return 0.0F;
        }

        return 1.0F / smoothed_frame_seconds_;
    }

} // namespace delta::grfx
