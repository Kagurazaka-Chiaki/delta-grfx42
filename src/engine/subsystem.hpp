#ifndef DELTA_GRFX_ENGINE_CORE_SUBSYSTEM_HPP
#define DELTA_GRFX_ENGINE_CORE_SUBSYSTEM_HPP

namespace delta::grfx {

    // Subsystem 是长期存在的生命周期和依赖边界。
    // 它用于启动、关闭和协调能力，不应被当作普通帧处理步骤的泛称。
    class Subsystem {
      public:
        Subsystem()                             = default;
        Subsystem(Subsystem const &)            = delete;
        Subsystem &operator=(Subsystem const &) = delete;
        Subsystem(Subsystem &&)                 = delete;
        Subsystem &operator=(Subsystem &&)      = delete;
        virtual ~Subsystem()                    = default;

        virtual void startup() {}

        virtual void shutdown() {}

        virtual void beginFrame() {}

        virtual void update(float dt) {
            (void) dt;
        }

        virtual void endFrame() {}
    };

} // namespace delta::grfx

#endif // DELTA_GRFX_ENGINE_CORE_SUBSYSTEM_HPP
