#ifndef DELTA_GRFX_TESTS_SCENE_SCHEMA_TEST_HELPERS_HPP
#define DELTA_GRFX_TESTS_SCENE_SCHEMA_TEST_HELPERS_HPP

#include "core/reflection.hpp"
#include "core/type_id.hpp"
#include "scene/component/hierarchy/component.hpp"
#include "scene/component/registry.hpp"
#include "scene/entity.hpp"
#include "scene/schema.hpp"
#include "scene/world.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <initializer_list>
#include <optional>
#include <span>
#include <string_view>

#include "feature/builtin.hpp"
#include "feature/directional_light/component.hpp"
#include "feature/model/component.hpp"
#include "feature/point_light/component.hpp"
#include "feature/skybox/component.hpp"
#include "feature/static_mesh/component.hpp"

namespace delta::grfx::scene::test {

    [[nodiscard]] inline SceneComponentRegistry const &sceneRegistry() noexcept {
        return feature::builtinFeatureCatalog().sceneComponentRegistry();
    }

    [[nodiscard]] inline std::span<SceneComponentRegistryEntry const> sceneEntries() noexcept {
        return sceneRegistry().entries();
    }

    template<typename ComponentT>
    void destroyTestDraft(void *object) noexcept {
        delete static_cast<ComponentT *>(object);
    }

    inline void addOptionalRegistryComponents(World &world, EntityId entity) {
        world.setComponent(entity, scene::HierarchyComponent{});
        world.setComponent(entity, scene::StaticMeshComponent{});
        world.setComponent(entity, scene::ModelComponent{});
        world.setComponent(entity, scene::DirectionalLightComponent{});
        world.setComponent(entity, scene::PointLightComponent{});
        world.setComponent(entity, scene::SkyboxComponent{});
    }

    inline void checkTypeFieldsAreValid(core::TypeInfo const &info) {
        CHECK_FALSE(info.fields.empty());
        for (std::size_t index = 0; index < info.fields.size(); ++index) {
            core::FieldInfo const &field = info.fields[index];
            CHECK_FALSE(field.name.empty());
            CHECK(field.type_id.isValid());
            CHECK(field.size > 0);
            CHECK(field.alignment > 0);
            CHECK(field.const_address != nullptr);
            CHECK(field.mutable_address != nullptr);
            if (field.has_stable_offset) {
                CHECK(field.offset + field.size <= info.size);
            }

            for (std::size_t other = index + 1U; other < info.fields.size(); ++other) {
                CHECK(field.name != info.fields[other].name);
            }
        }
    }

    inline void checkSchemaHasFields(SceneComponentKind kind, std::initializer_list<std::string_view> names) {
        std::optional<ComponentSchema> const schema = componentSchema(sceneRegistry(), kind);
        CHECK(schema.has_value());
        if (!schema.has_value()) {
            return;
        }

        checkTypeFieldsAreValid(schema->contract.type_info);
        for (std::string_view const name: names) {
            CHECK(core::hasField(schema->contract.type_info, name));
        }
    }

    inline void checkSchemaHasFields(std::string_view component_id, std::initializer_list<std::string_view> names) {
        std::optional<ComponentSchema> const schema = componentSchema(sceneRegistry(), component_id);
        CHECK(schema.has_value());
        if (!schema.has_value()) {
            return;
        }

        checkTypeFieldsAreValid(schema->contract.type_info);
        for (std::string_view const name: names) {
            CHECK(core::hasField(schema->contract.type_info, name));
        }
    }

    inline schema::PropertySchema const *findComponentProperty(SceneComponentKind kind, std::string_view property_id) {
        SceneComponentRegistryEntry const *entry = sceneRegistry().find(kind);
        CHECK(entry != nullptr);
        if (entry == nullptr) {
            return nullptr;
        }

        auto const iter = std::ranges::find_if(
            entry->properties(),
            [property_id](schema::PropertySchema const &property) {
                return property.id == property_id;
            }
        );
        if (iter == entry->properties().end()) {
            return nullptr;
        }
        return &*iter;
    }

    inline schema::PropertySchema const *findComponentProperty(
        std::string_view component_id,
        std::string_view property_id
    ) {
        SceneComponentRegistryEntry const *entry = sceneRegistry().findBySchemaId(component_id);
        CHECK(entry != nullptr);
        if (entry == nullptr) {
            return nullptr;
        }

        auto const iter = std::ranges::find_if(
            entry->properties(),
            [property_id](schema::PropertySchema const &property) {
                return property.id == property_id;
            }
        );
        if (iter == entry->properties().end()) {
            return nullptr;
        }
        return &*iter;
    }

} // namespace delta::grfx::scene::test

#endif // DELTA_GRFX_TESTS_SCENE_SCHEMA_TEST_HELPERS_HPP
