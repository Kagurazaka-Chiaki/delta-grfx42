#include "engine/subsystem/input_subsystem.hpp"

#include "core/logger.hpp"
#include "engine/subsystem/window_subsystem.hpp"
#include "input/input_provider.hpp"
#include "input/input_snapshot.hpp"
#include "platform/glfw/glfw_input_provider.hpp"

#include <memory>

namespace delta::grfx {

    void InputSubsystem::startup(WindowSubsystem &window) {
        DELTA_GRFX_LOG_INFO("Starting input subsystem.");
        window_               = &window;
        provider_             = std::make_unique<input::GlfwInputProvider>(window.window());
        previous_raw_state_   = {};
        snapshot_             = {};
        frame_id_             = 0;
        previous_state_valid_ = false;
    }

    void InputSubsystem::shutdown() {
        provider_.reset();
        window_               = nullptr;
        previous_raw_state_   = {};
        snapshot_             = {};
        frame_id_             = 0;
        previous_state_valid_ = false;
    }

    void InputSubsystem::beginFrame() {
        ++frame_id_;
        snapshot_.frame_id              = frame_id_;
        snapshot_.mouse.delta_x         = 0.0F;
        snapshot_.mouse.delta_y         = 0.0F;
        snapshot_.mouse.wheel_y         = 0.0F;
        snapshot_.mouse.left.pressed    = false;
        snapshot_.mouse.left.released   = false;
        snapshot_.mouse.middle.pressed  = false;
        snapshot_.mouse.middle.released = false;
        snapshot_.mouse.right.pressed   = false;
        snapshot_.mouse.right.released  = false;
        snapshot_.keyboard.w.pressed    = false;
        snapshot_.keyboard.w.released   = false;
        snapshot_.keyboard.a.pressed    = false;
        snapshot_.keyboard.a.released   = false;
        snapshot_.keyboard.s.pressed    = false;
        snapshot_.keyboard.s.released   = false;
        snapshot_.keyboard.d.pressed    = false;
        snapshot_.keyboard.d.released   = false;
        snapshot_.keyboard.q.pressed    = false;
        snapshot_.keyboard.q.released   = false;
        snapshot_.keyboard.e.pressed    = false;
        snapshot_.keyboard.e.released   = false;
        snapshot_.keyboard.z.pressed    = false;
        snapshot_.keyboard.z.released   = false;
        snapshot_.keyboard.y.pressed    = false;
        snapshot_.keyboard.y.released   = false;
    }

    void InputSubsystem::update(float) {
        if (provider_ == nullptr) {
            return;
        }

        input::RawInputState const current_raw_state = provider_->sample();
        input::RawInputState const previous_raw_state =
            previous_state_valid_ ? previous_raw_state_ : current_raw_state;

        snapshot_             = input::buildInputSnapshot(frame_id_, previous_raw_state, current_raw_state);
        previous_raw_state_   = current_raw_state;
        previous_state_valid_ = true;
    }

    void InputSubsystem::endFrame() {
    }

    input::InputSnapshot const &InputSubsystem::snapshot() const noexcept {
        return snapshot_;
    }

} // namespace delta::grfx
