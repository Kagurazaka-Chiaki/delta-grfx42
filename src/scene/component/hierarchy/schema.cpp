#include "scene/component/hierarchy/schema.hpp"

#include "core/reflection.hpp"
#include "scene/component/hierarchy/component.hpp"
#include "scene/component/registration.hpp"
#include "scene/reflection.hpp"

#include <array>
#include <span>
#include <string>

#include "schema/action.hpp"
#include "schema/component.hpp"
#include "schema/definition/property_builder.hpp"
#include "schema/property.hpp"
#include "schema/property_lens.hpp"

namespace delta::grfx::scene::detail {
    namespace {

        struct HierarchyParentTextLens {
            using Value                     = std::string;
            static constexpr bool kWritable = false;

            [[nodiscard]] static schema::PropertyLensReadResult<Value> read(HierarchyComponent const &component) {
                if (!component.parent.has_value()) {
                    return schema::propertyLensReadOk(Value{"Root"});
                }

                EntityId const parent = *component.parent;
                return schema::propertyLensReadOk(
                    std::to_string(parent.index) + ":" + std::to_string(parent.generation)
                );
            }
        };

        using HierarchyParentTextBinding =
            schema::ObjectPropertyLensBinding<HierarchyComponent, HierarchyParentTextLens>;

        constexpr std::array<schema::PropertySchema, 1> kHierarchyProperties{
            schema::readonlyBoundText<HierarchyParentTextBinding>(
                "scene.hierarchy.parent",
                schema::ui("Hierarchy", "Parent", schema::PropertyUiControl::TextValue, 0)
            ),
        };
        constexpr std::array<schema::ActionSchema, 0> kNoActions{};

    } // namespace

    ComponentSchema hierarchyComponentSchema() noexcept {
        return ComponentSchema{
            SceneComponentKind::Hierarchy,
            schema::ComponentSchema{
                                    "scene.hierarchy",
                                    "Hierarchy",
                                    core::typeInfo<HierarchyComponent>(),
                                    std::span{kHierarchyProperties},
                                    std::span{kNoActions},
                                    },
            true,
            true,
        };
    }

    void registerHierarchyFeature(SceneComponentRegistryBuilder &registry) {
        registry.add(sceneComponentDesc<HierarchyComponent>(hierarchyComponentSchema()));
    }

} // namespace delta::grfx::scene::detail
