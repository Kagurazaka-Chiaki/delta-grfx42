#ifndef DELTA_GRFX_FEATURE_BUILTIN_HPP
#define DELTA_GRFX_FEATURE_BUILTIN_HPP

#include "command/scene/component_command_binding.hpp"
#include "core/result.hpp"
#include "scene/component/registration.hpp"

#include <span>
#include <vector>

#include "persist/scene/scene_component_codec_registry.hpp"

namespace delta::grfx::feature {

    // FeatureRegistrationTargets 是跨层 feature composition 的启动期桥接入口。
    // 各 registry 的 ownership 仍属于原模块；这里仅把它们组合给 registerXFeature 使用。
    struct FeatureRegistrationTargets {
        scene::SceneComponentRegistryBuilder                 &scene;
        command::SceneComponentCommandBindingRegistryBuilder &command;
        persist::scene::SceneComponentCodecRegistry          &scene_persist;
    };

    // BuiltinFeatureCatalog 拥有 builtin feature registry 表。
    // 它是启动期 feature composition 产物，不是运行期 service locator。
    class BuiltinFeatureCatalog {
      public:
        BuiltinFeatureCatalog();

        [[nodiscard]] scene::SceneComponentRegistry const                       &sceneComponentRegistry() const noexcept;
        [[nodiscard]] std::span<command::SceneComponentCommandBindingDesc const> componentCommandBindings() const noexcept;
        [[nodiscard]] persist::scene::SceneComponentCodecRegistry const         &sceneComponentCodecs() const noexcept;
        [[nodiscard]] core::Status const                                        &registrationStatus() const noexcept;

      private:
        scene::SceneComponentRegistry                          scene_registry_;
        std::vector<command::SceneComponentCommandBindingDesc> component_command_bindings_;
        persist::scene::SceneComponentCodecRegistry            scene_component_codecs_;
        core::Status                                           registration_status_;
    };

    [[nodiscard]] BuiltinFeatureCatalog const &builtinFeatureCatalog() noexcept;

    [[nodiscard]] core::Status registerBuiltinFeatures(FeatureRegistrationTargets &targets);

} // namespace delta::grfx::feature

#endif // DELTA_GRFX_FEATURE_BUILTIN_HPP
