#ifndef DELTA_GRFX_ENGINE_SUBSYSTEM_INPUT_SUBSYSTEM_HPP
#define DELTA_GRFX_ENGINE_SUBSYSTEM_INPUT_SUBSYSTEM_HPP

#include "engine/subsystem.hpp"
#include "input/input_provider.hpp"
#include "input/input_snapshot.hpp"

#include <memory>

namespace delta::grfx {

    class WindowSubsystem;

    // InputSubsystem 是输入采样能力的生命周期边界。
    // 它把平台原始输入归一化为帧级快照，不解释具体 editor 或 gameplay 意图。
    class InputSubsystem : public Subsystem {
      public:
        using Subsystem::startup;

        void startup(WindowSubsystem &window);
        void shutdown() override;
        void beginFrame() override;
        void update(float dt) override;
        void endFrame() override;

        [[nodiscard]] input::InputSnapshot const &snapshot() const noexcept;

      private:
        WindowSubsystem                      *window_ = nullptr;
        std::unique_ptr<input::InputProvider> provider_;
        input::RawInputState                  previous_raw_state_;
        input::InputSnapshot                  snapshot_;
        core::u64                             frame_id_             = 0;
        bool                                  previous_state_valid_ = false;
    };

} // namespace delta::grfx

#endif // DELTA_GRFX_ENGINE_SUBSYSTEM_INPUT_SUBSYSTEM_HPP
