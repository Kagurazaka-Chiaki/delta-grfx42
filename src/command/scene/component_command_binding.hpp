#ifndef DELTA_GRFX_COMMAND_SCENE_COMPONENT_COMMAND_BINDING_HPP
#define DELTA_GRFX_COMMAND_SCENE_COMPONENT_COMMAND_BINDING_HPP

#include "command/core/command.hpp"
#include "command/property/property.hpp"
#include "command/property/set_property.hpp"
#include "core/type_id.hpp"
#include "scene/component/registry.hpp"
#include "scene/entity.hpp"
#include "scene/validation.hpp"
#include "scene/world.hpp"

#include <memory>
#include <span>
#include <string_view>
#include <utility>
#include <vector>

namespace delta::grfx::command {

    using ErasedSetSceneComponentCommandFn = std::unique_ptr<Command> (*)(
        scene::EntityId,
        scene::SceneComponentKind,
        std::string_view,
        scene::SceneComponentRegistry const &,
        void const *,
        void const *,
        PropertyChangeDesc const *
    );

    struct SceneComponentSetCommandDesc {
        std::string_view                 default_label;
        ErasedSetSceneComponentCommandFn create = nullptr;
    };

    // SceneComponentCommandBindingDesc 描述 scene component 在 command 层的绑定能力。
    // 它是跨层命令协议，不是 component metadata 的事实源；schema 身份必须来自 scene registry。
    // 它不进入 scene registry，避免 scene 层反向依赖 command/editor/render 的行为语义。
    struct SceneComponentCommandBindingDesc {
        scene::SceneComponentKind    component_kind = scene::SceneComponentKind::Identity;
        std::string_view             component_id;
        core::TypeId                 component_type;
        CommandChangeFlags           change_flags = CommandChangeFlags::SceneComponent;
        SceneComponentSetCommandDesc set_component;
    };

    class SceneComponentCommandBindingRegistryBuilder {
      public:
        void add(SceneComponentCommandBindingDesc desc) {
            bindings_.push_back(desc);
        }

        [[nodiscard]] std::vector<SceneComponentCommandBindingDesc> takeBindings() && {
            return std::move(bindings_);
        }

      private:
        std::vector<SceneComponentCommandBindingDesc> bindings_;
    };

    [[nodiscard]] PropertyChangeDesc sceneComponentCommandChangeDesc(
        scene::SceneComponentRegistry const              &scene_registry,
        std::span<SceneComponentCommandBindingDesc const> bindings,
        scene::SceneComponentKind                         kind,
        std::string_view                                  label
    );
    [[nodiscard]] PropertyChangeDesc sceneComponentCommandChangeDescForSchemaId(
        scene::SceneComponentRegistry const              &scene_registry,
        std::span<SceneComponentCommandBindingDesc const> bindings,
        std::string_view                                  component_id,
        std::string_view                                  label
    );
    [[nodiscard]] PropertyChangeDesc sceneComponentCommandDefaultChangeDesc(
        scene::SceneComponentRegistry const              &scene_registry,
        std::span<SceneComponentCommandBindingDesc const> bindings,
        scene::SceneComponentKind                         kind
    );

    template<typename ComponentT>
    [[nodiscard]] std::unique_ptr<Command> createErasedSetSceneComponentCommand(
        scene::EntityId           entity,
        scene::SceneComponentKind kind,
        std::string_view,
        scene::SceneComponentRegistry const &scene_registry,
        void const                          *before_value,
        void const                          *after_value,
        PropertyChangeDesc const            *desc
    ) {
        if (before_value == nullptr || after_value == nullptr) {
            return nullptr;
        }

        PropertyChangeDesc command_desc =
            desc == nullptr ? sceneComponentCommandDefaultChangeDesc(scene_registry, {}, kind) : *desc;
        return std::make_unique<SetPropertyCommand<ComponentT>>(
            std::move(command_desc),
            *static_cast<ComponentT const *>(before_value),
            *static_cast<ComponentT const *>(after_value),
            [entity](CommandContext &context, ComponentT const &value) {
                context.world.setComponent(entity, value);
            },
            [entity, &scene_registry, kind](CommandContext const &context) {
                return scene::validateCanEditComponent(context.world, entity, scene_registry, kind);
            }
        );
    }

    template<typename ComponentT>
    [[nodiscard]] std::unique_ptr<Command> createErasedSetSceneComponentCommandForSchema(
        scene::EntityId entity,
        scene::SceneComponentKind,
        std::string_view                     component_id,
        scene::SceneComponentRegistry const &scene_registry,
        void const                          *before_value,
        void const                          *after_value,
        PropertyChangeDesc const            *desc
    ) {
        if (before_value == nullptr || after_value == nullptr || desc == nullptr) {
            return nullptr;
        }

        return std::make_unique<SetPropertyCommand<ComponentT>>(
            *desc,
            *static_cast<ComponentT const *>(before_value),
            *static_cast<ComponentT const *>(after_value),
            [entity](CommandContext &context, ComponentT const &value) {
                context.world.setComponent(entity, value);
            },
            [entity, component_id, &scene_registry](CommandContext const &context) {
                return scene::validateCanEditComponent(context.world, entity, scene_registry, component_id);
            }
        );
    }

    template<typename ComponentT>
    class SceneComponentCommandBindingBuilder {
      public:
        SceneComponentCommandBindingBuilder(
            SceneComponentCommandBindingRegistryBuilder &registry,
            scene::SceneComponentKind                    kind
        )
            : registry_(&registry) {
            desc_.component_kind = kind;
            desc_.component_type = core::typeId<ComponentT>();
        }

        SceneComponentCommandBindingBuilder &changeFlags(CommandChangeFlags flags) noexcept {
            desc_.change_flags = flags;
            return *this;
        }

        SceneComponentCommandBindingBuilder &schemaId(std::string_view component_id) noexcept {
            desc_.component_id = component_id;
            return *this;
        }

        SceneComponentCommandBindingBuilder &setComponentCommand(std::string_view default_label) noexcept {
            desc_.set_component = SceneComponentSetCommandDesc{
                .default_label = default_label,
                .create        = desc_.component_id.empty()
                                   ? createErasedSetSceneComponentCommand<ComponentT>
                                   : createErasedSetSceneComponentCommandForSchema<ComponentT>,
            };
            return *this;
        }

        void commit() {
            registry_->add(desc_);
        }

      private:
        SceneComponentCommandBindingRegistryBuilder *registry_ = nullptr;
        SceneComponentCommandBindingDesc             desc_;
    };

    template<typename ComponentT>
    [[nodiscard]] SceneComponentCommandBindingBuilder<ComponentT> componentCommandBinding(
        SceneComponentCommandBindingRegistryBuilder &registry,
        scene::SceneComponentKind                    kind
    ) {
        return SceneComponentCommandBindingBuilder<ComponentT>{registry, kind};
    }

    [[nodiscard]] SceneComponentCommandBindingDesc const *sceneComponentCommandBinding(
        std::span<SceneComponentCommandBindingDesc const> bindings,
        scene::SceneComponentKind                         kind
    ) noexcept;
    [[nodiscard]] SceneComponentCommandBindingDesc const *sceneComponentCommandBindingForSchemaId(
        std::span<SceneComponentCommandBindingDesc const> bindings,
        scene::SceneComponentRegistry const              &scene_registry,
        std::string_view                                  component_id
    ) noexcept;
    [[nodiscard]] CommandChangeFlags sceneComponentCommandChangeFlags(
        std::span<SceneComponentCommandBindingDesc const> bindings,
        scene::SceneComponentKind                         kind
    ) noexcept;
    [[nodiscard]] CommandChangeFlags sceneComponentCommandChangeFlagsForSchemaId(
        std::span<SceneComponentCommandBindingDesc const> bindings,
        scene::SceneComponentRegistry const              &scene_registry,
        std::string_view                                  component_id
    ) noexcept;
    [[nodiscard]] std::unique_ptr<Command> makeErasedSetSceneComponentCommand(
        scene::SceneComponentRegistry const              &scene_registry,
        std::span<SceneComponentCommandBindingDesc const> bindings,
        scene::SceneComponentKind                         kind,
        scene::EntityId                                   entity,
        void const                                       *before_value,
        void const                                       *after_value,
        PropertyChangeDesc const                         *desc = nullptr
    );
    [[nodiscard]] std::unique_ptr<Command> makeErasedSetSceneComponentCommandForSchemaId(
        scene::SceneComponentRegistry const              &scene_registry,
        std::span<SceneComponentCommandBindingDesc const> bindings,
        std::string_view                                  component_id,
        scene::EntityId                                   entity,
        void const                                       *before_value,
        void const                                       *after_value,
        PropertyChangeDesc const                         *desc = nullptr
    );

} // namespace delta::grfx::command

#endif // DELTA_GRFX_COMMAND_SCENE_COMPONENT_COMMAND_BINDING_HPP
