#include "scene/component/identity/schema.hpp"

#include "core/reflection.hpp"
#include "scene/component/identity/component.hpp"
#include "scene/component/registration.hpp"
#include "scene/reflection.hpp" // IWYU pragma: keep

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

        struct IdentityGuidLens {
            using Value                     = std::string;
            static constexpr bool kWritable = false;

            [[nodiscard]] static schema::PropertyLensReadResult<Value> read(EntityGuid const &guid) {
                return schema::propertyLensReadOk(
                    std::to_string(static_cast<unsigned long long>(guid.high)) + ":" +
                    std::to_string(static_cast<unsigned long long>(guid.low))
                );
            }
        };

        using IdentityGuidBinding =
            schema::MemberPropertyLensBinding<IdentityComponent, &IdentityComponent::guid, IdentityGuidLens>;

        constexpr std::array<schema::ActionSchema, 0> kNoActions{};

        constexpr std::array<schema::PropertySchema, 3> kIdentityProperties{
            schema::reflectedString(
                "scene.identity.name",
                "name",
                schema::ui("Identity", "Name", schema::PropertyUiControl::TextBox, 0)
            ),
            schema::reflectedString(
                "scene.identity.stable_path",
                "stable_path",
                schema::ui("Identity", "Stable Path", schema::PropertyUiControl::TextBox, 1)
            ),
            schema::readonlyBoundText<IdentityGuidBinding>(
                "scene.identity.guid",
                schema::ui("Identity", "Guid", schema::PropertyUiControl::TextValue, 2)
            ),
        };

    } // namespace

    ComponentSchema identityComponentSchema() noexcept {
        return ComponentSchema{
            SceneComponentKind::Identity,
            schema::ComponentSchema{
                                    "scene.identity",
                                    "Identity",
                                    core::typeInfo<IdentityComponent>(),
                                    std::span{kIdentityProperties},
                                    std::span{kNoActions},
                                    },
            true,
            false,
        };
    }

    void registerIdentityFeature(SceneComponentRegistryBuilder &registry) {
        registry.add(sceneComponentDesc<IdentityComponent>(identityComponentSchema()));
    }

} // namespace delta::grfx::scene::detail
