#include "scene/schema.hpp"

#include "scene/component/registry.hpp"

#include <cassert>
#include <optional>
#include <string_view>
#include <vector>

#include "schema/runtime/registry.hpp"

namespace delta::grfx::scene {
    std::vector<ComponentSchema> componentSchemas(SceneComponentRegistry const &registry) {
        std::vector<ComponentSchema> schemas;
        schemas.reserve(registry.entries().size());
        for (SceneComponentRegistryEntry const &entry: registry.entries()) {
            schemas.push_back(entry.schema);
        }
        return schemas;
    }

    std::optional<ComponentSchema> componentSchema(
        SceneComponentRegistry const &registry,
        SceneComponentKind            kind
    ) noexcept {
        SceneComponentRegistryEntry const *entry = registry.find(kind);
        if (entry != nullptr) {
            return entry->schema;
        }
        return std::nullopt;
    }

    std::optional<ComponentSchema> componentSchema(
        SceneComponentRegistry const &registry,
        std::string_view              component_id
    ) noexcept {
        SceneComponentRegistryEntry const *entry = registry.findBySchemaId(component_id);
        if (entry != nullptr) {
            return entry->schema;
        }
        return std::nullopt;
    }

    std::string_view componentKindName(
        SceneComponentRegistry const &registry,
        SceneComponentKind            kind
    ) noexcept {
        if (std::optional<ComponentSchema> const schema = componentSchema(registry, kind); schema.has_value()) {
            return schema->contract.label;
        }
        return "Unknown";
    }

    void registerComponentSchemas(schema::SchemaRegistry &schema_registry, SceneComponentRegistry const &registry) {
        for (SceneComponentRegistryEntry const &entry: registry.entries()) {
            ComponentSchema const     &component_schema = entry.schema;
            schema::AccessStatus const status           = schema_registry.registerComponent(component_schema.contract);
            if (!core::ok(status)) {
                assert(false && "Scene component schema registration failed.");
            }
        }
    }

} // namespace delta::grfx::scene
