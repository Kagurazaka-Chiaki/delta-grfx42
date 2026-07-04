#include "editor/imgui/inspectors/property_handle.hpp"

#include "scene/schema_world_adapter.hpp"

#include <utility>

#include "schema/component.hpp"
#include "schema/runtime/registry.hpp"

namespace delta::grfx::editor::imgui {
    namespace {

        [[nodiscard]] schema::AccessStatus invalidHandleStatus() {
            return core::fail(schema::AccessErrorCode::InvalidObject, "Property handle is invalid.");
        }

    } // namespace

    PropertyHandle PropertyHandle::invalid(schema::AccessStatus status) {
        PropertyHandle handle{};
        handle.status_ = std::move(status);
        return handle;
    }

    PropertyHandle::PropertyHandle(
        schema::SchemaRegistry const      &registry,
        scene::ScenePropertyAccessContext &access,
        schema::ComponentSchema const     &component_schema,
        schema::PropertySchema const      &property,
        EditorPropertyPresentation const  &presentation
    )
        : registry_(&registry)
        , access_(&access)
        , component_schema_(&component_schema)
        , property_(&property)
        , presentation_(&presentation)
        , status_(core::success<schema::AccessErrorCode>()) {
    }

    bool PropertyHandle::valid() const noexcept {
        return registry_ != nullptr && access_ != nullptr && component_schema_ != nullptr && property_ != nullptr &&
               presentation_ != nullptr && core::ok(status_);
    }

    bool PropertyHandle::readonly() const noexcept {
        if (!valid()) {
            return true;
        }
        return property_->edit_policy != schema::PropertyEditPolicy::ReadWrite ||
               presentation_->commit_mode == EditorPropertyCommitMode::Readonly;
    }

    schema::AccessStatus const &PropertyHandle::status() const noexcept {
        return status_;
    }

    PropertyHandleValueState PropertyHandle::valueState() const noexcept {
        if (!valid()) {
            return PropertyHandleValueState::Invalid;
        }
        if (readonly()) {
            return PropertyHandleValueState::Readonly;
        }
        return PropertyHandleValueState::Valid;
    }

    std::string_view PropertyHandle::componentId() const noexcept {
        return component_schema_ != nullptr ? component_schema_->id : std::string_view{};
    }

    std::string_view PropertyHandle::propertyId() const noexcept {
        return property_ != nullptr ? property_->id : std::string_view{};
    }

    schema::PropertySchema const &PropertyHandle::property() const noexcept {
        return *property_;
    }

    EditorPropertyPresentation const &PropertyHandle::presentation() const noexcept {
        return *presentation_;
    }

    schema::SchemaOperationOutcome PropertyHandle::read(schema::PropertyValue &out_value) const {
        if (!valid()) {
            return schema::operation(core::ok(status_) ? invalidHandleStatus() : status_);
        }
        schema::PropertyAccessContext const property_context = access_->propertyContext();
        return registry_->readProperty(component_schema_->id, property_->id, property_context, out_value);
    }

    PropertyEditPayload PropertyHandle::makeEditPayload(schema::PropertyValue value) const {
        return PropertyEditPayload{
            .component_id = componentId(),
            .property_id  = propertyId(),
            .value        = std::move(value),
            .edit_policy  = valid() ? property_->edit_policy : schema::PropertyEditPolicy::Readonly,
            .commit_mode  = valid() ? presentation_->commit_mode : EditorPropertyCommitMode::Readonly,
        };
    }

} // namespace delta::grfx::editor::imgui
