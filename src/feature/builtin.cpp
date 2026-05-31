#include "feature/builtin.hpp"

#include "command/scene/component_command_binding.hpp"
#include "scene/component/hierarchy/component.hpp"
#include "scene/component/hierarchy/persist.hpp"
#include "scene/component/hierarchy/schema.hpp"
#include "scene/component/identity/component.hpp"
#include "scene/component/identity/schema.hpp"
#include "scene/component/transform/component.hpp"
#include "scene/component/transform/persist.hpp"
#include "scene/component/transform/schema.hpp"
#include "scene/reflection.hpp" // IWYU pragma: keep

#include <utility>

namespace delta::grfx::feature {
    core::Status registerCameraFeature(FeatureRegistrationTargets &targets);
    core::Status registerDirectionalLightFeature(FeatureRegistrationTargets &targets);
    core::Status registerPointLightFeature(FeatureRegistrationTargets &targets);
    core::Status registerSkyboxFeature(FeatureRegistrationTargets &targets);
    core::Status registerStaticMeshFeature(FeatureRegistrationTargets &targets);
    core::Status registerModelFeature(FeatureRegistrationTargets &targets);

    namespace {

        [[nodiscard]] core::Status registerIdentityFeature(FeatureRegistrationTargets &targets) {
            scene::detail::registerIdentityFeature(targets.scene);
            command::componentCommandBinding<scene::IdentityComponent>(targets.command, scene::SceneComponentKind::Identity)
                .changeFlags(command::CommandChangeFlags::Identity)
                .setComponentCommand("Edit Identity")
                .commit();
            return {};
        }

        [[nodiscard]] core::Status registerTransformFeature(FeatureRegistrationTargets &targets) {
            scene::detail::registerTransformFeature(targets.scene);
            command::componentCommandBinding<scene::TransformComponent>(targets.command, scene::SceneComponentKind::Transform)
                .changeFlags(command::CommandChangeFlags::Transform)
                .setComponentCommand("Edit Transform")
                .commit();
            return scene::registerTransformScenePersistCodec(targets.scene_persist);
        }

        [[nodiscard]] core::Status registerHierarchyFeature(FeatureRegistrationTargets &targets) {
            scene::detail::registerHierarchyFeature(targets.scene);
            command::componentCommandBinding<scene::HierarchyComponent>(targets.command, scene::SceneComponentKind::Hierarchy)
                .changeFlags(command::CommandChangeFlags::Hierarchy)
                .setComponentCommand("Edit Hierarchy")
                .commit();
            return scene::registerHierarchyScenePersistCodec(targets.scene_persist);
        }

        [[nodiscard]] core::Status registerBuiltinExtensionFeatures(FeatureRegistrationTargets &targets) {
            core::Status status = registerDirectionalLightFeature(targets);
            if (!core::ok(status)) {
                return status;
            }
            status = registerPointLightFeature(targets);
            if (!core::ok(status)) {
                return status;
            }
            status = registerSkyboxFeature(targets);
            if (!core::ok(status)) {
                return status;
            }
            status = registerStaticMeshFeature(targets);
            if (!core::ok(status)) {
                return status;
            }
            return registerModelFeature(targets);
        }

    } // namespace

    BuiltinFeatureCatalog::BuiltinFeatureCatalog() {
        scene::SceneComponentRegistryBuilder                 scene_registry;
        command::SceneComponentCommandBindingRegistryBuilder command_registry;
        FeatureRegistrationTargets                           targets{
            .scene         = scene_registry,
            .command       = command_registry,
            .scene_persist = scene_component_codecs_,
        };

        registration_status_ = registerBuiltinFeatures(targets);
        if (!core::ok(registration_status_)) {
            return;
        }

        // Catalog 固化启动期组合结果，运行期只读查询不重新拼装 registry。
        scene_registry_             = std::move(scene_registry).build();
        component_command_bindings_ = std::move(command_registry).takeBindings();
    }

    scene::SceneComponentRegistry const &BuiltinFeatureCatalog::sceneComponentRegistry() const noexcept {
        return scene_registry_;
    }

    std::span<command::SceneComponentCommandBindingDesc const> BuiltinFeatureCatalog::componentCommandBindings() const noexcept {
        return component_command_bindings_;
    }

    persist::scene::SceneComponentCodecRegistry const &BuiltinFeatureCatalog::sceneComponentCodecs() const noexcept {
        return scene_component_codecs_;
    }

    core::Status const &BuiltinFeatureCatalog::registrationStatus() const noexcept {
        return registration_status_;
    }

    BuiltinFeatureCatalog const &builtinFeatureCatalog() noexcept {
        static BuiltinFeatureCatalog const kCatalog;
        return kCatalog;
    }

    core::Status registerBuiltinFeatures(FeatureRegistrationTargets &targets) {
        core::Status status = registerIdentityFeature(targets);
        if (!core::ok(status)) {
            return status;
        }
        status = registerTransformFeature(targets);
        if (!core::ok(status)) {
            return status;
        }
        status = registerHierarchyFeature(targets);
        if (!core::ok(status)) {
            return status;
        }
        status = registerCameraFeature(targets);
        if (!core::ok(status)) {
            return status;
        }
        return registerBuiltinExtensionFeatures(targets);
    }

} // namespace delta::grfx::feature
