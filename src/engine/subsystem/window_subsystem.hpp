#ifndef DELTA_GRFX_ENGINE_SUBSYSTEM_WINDOW_SUBSYSTEM_HPP
#define DELTA_GRFX_ENGINE_SUBSYSTEM_WINDOW_SUBSYSTEM_HPP

#include "core/result.hpp"
#include "engine/subsystem.hpp"
#include "platform/window.hpp"

namespace delta::grfx {

    // WindowSubsystem 是平台窗口能力的生命周期边界。
    // 它拥有窗口对象和事件泵，不承担渲染、输入解释或场景状态职责。
    class WindowSubsystem : public Subsystem {
      public:
        using Subsystem::startup;

        core::Status startup(WindowDesc desc);
        void         shutdown() override;

        [[nodiscard]] bool isOpen() const;
        void               pollEvents();
        void               setTitle(std::string_view title);
        void               swapBuffers();

        [[nodiscard]] FramebufferSize framebufferSize() const;
        [[nodiscard]] Window         &window();

      private:
        Window window_;
    };

} // namespace delta::grfx

#endif // DELTA_GRFX_ENGINE_SUBSYSTEM_WINDOW_SUBSYSTEM_HPP
