#ifndef DELTA_GRFX_SCENE_COMPONENT_DESC_HPP
#define DELTA_GRFX_SCENE_COMPONENT_DESC_HPP

#include "core/type_id.hpp"
#include "scene/entity.hpp"
#include "scene/schema.hpp"

#include <span>

#include "schema/error.hpp"

namespace delta::grfx::scene {

    class World;

    struct SceneComponentDraft {
        using DestroyFn = void (*)(void *object) noexcept;

        void        *object  = nullptr;
        core::TypeId type_id = {};
        DestroyFn    destroy = nullptr;

        SceneComponentDraft() = default;
        SceneComponentDraft(void *object, core::TypeId type_id, DestroyFn destroy) noexcept;
        SceneComponentDraft(SceneComponentDraft const &)            = delete;
        SceneComponentDraft &operator=(SceneComponentDraft const &) = delete;
        SceneComponentDraft(SceneComponentDraft &&other) noexcept;
        SceneComponentDraft &operator=(SceneComponentDraft &&other) noexcept;
        ~SceneComponentDraft();

        void reset() noexcept;
    };

    // clang-format: off
    using SceneComponentHasFn         = bool (*)(World const &world, EntityId entity) noexcept;
    using SceneComponentRemovableFn   = bool (*)(World const &world, EntityId entity, ComponentSchema const &schema) noexcept;
    using SceneComponentDraftCreateFn = SceneComponentDraft (*)(World const &world, EntityId entity);
    using SceneComponentDraftCommitFn = schema::AccessStatus (*)(World &world, EntityId entity, SceneComponentDraft const &draft);

    // clang-format: on

    struct SceneComponentOps {
        SceneComponentHasFn         has          = nullptr;
        SceneComponentRemovableFn   removable    = nullptr;
        SceneComponentDraftCreateFn create_draft = nullptr;
        SceneComponentDraftCommitFn commit_draft = nullptr;
    };

    // SceneComponentPropertyFacet 预留给 AI-first / editor 查询用的可操作属性视图。
    // 当前它只是 schema contract 的轻量投影；后续只有在承载权限、来源、分组、
    // computed property 或 action affordance 时，才应扩展为真正的 facet。
    struct SceneComponentPropertyFacet {
        std::span<schema::PropertySchema const> properties;
        std::span<schema::ActionSchema const>   actions;
    };

    // SceneComponentDesc 是 scene component metadata 的唯一事实源。
    // 它只描述 schema 与 World 操作；registry、query、command、editor 层只能派生自己的索引、
    // 快照或绑定协议，不应重新定义 component 的 schema 事实。
    struct SceneComponentDesc {
        ComponentSchema   schema;
        SceneComponentOps ops;

        [[nodiscard]] SceneComponentPropertyFacet propertyFacet() const noexcept {
            return SceneComponentPropertyFacet{
                .properties = schema.contract.properties,
                .actions    = schema.contract.actions,
            };
        }

        [[nodiscard]] std::span<schema::PropertySchema const> properties() const noexcept {
            return schema.contract.properties;
        }

        [[nodiscard]] std::span<schema::ActionSchema const> actions() const noexcept {
            return schema.contract.actions;
        }
    };
} // namespace delta::grfx::scene

#endif // DELTA_GRFX_SCENE_COMPONENT_DESC_HPP
