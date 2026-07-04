#ifndef DELTA_GRFX_EDITOR_IMGUI_INSPECTORS_PROPERTY_HANDLE_HPP
#define DELTA_GRFX_EDITOR_IMGUI_INSPECTORS_PROPERTY_HANDLE_HPP

#include "editor/imgui/inspectors/property_schema.hpp"

#include <string_view>

#include "schema/error.hpp"
#include "schema/property.hpp"
#include "schema/value.hpp"

namespace delta::grfx::schema {
    struct ComponentSchema;
    class SchemaRegistry;
} // namespace delta::grfx::schema

namespace delta::grfx::scene {
    class ScenePropertyAccessContext;
} // namespace delta::grfx::scene

namespace delta::grfx::editor::imgui {

    enum class PropertyHandleValueState {
        Valid,
        Readonly,
        Invalid,
        Mixed,
    };

    // 一次编辑请求的最小身份与值载荷。
    // Payload 只描述“要改哪个 property、用什么值、按什么编辑策略处理”，不直接执行写入。
    struct PropertyEditPayload {
        std::string_view           component_id;
        std::string_view           property_id;
        schema::PropertyValue      value;
        schema::PropertyEditPolicy edit_policy = schema::PropertyEditPolicy::Readonly;
        EditorPropertyCommitMode   commit_mode = EditorPropertyCommitMode::Readonly;
    };

    // 属性句柄是 editor runtime 中的“属性地址”。
    // 它负责暴露 component/property identity、schema、presentation、读取入口和 edit payload 创建。
    // 它不负责 preview、commit、world 写回或 component draft 访问；所有持久化写入必须进入
    // EditorPropertyEditController。
    class PropertyHandle {
      public:
        [[nodiscard]] static PropertyHandle invalid(schema::AccessStatus status);

        PropertyHandle() = default;
        PropertyHandle(
            schema::SchemaRegistry const      &registry,
            scene::ScenePropertyAccessContext &access,
            schema::ComponentSchema const     &component_schema,
            schema::PropertySchema const      &property,
            EditorPropertyPresentation const  &presentation
        );

        [[nodiscard]] bool                        valid() const noexcept;
        [[nodiscard]] bool                        readonly() const noexcept;
        [[nodiscard]] schema::AccessStatus const &status() const noexcept;
        [[nodiscard]] PropertyHandleValueState    valueState() const noexcept;

        [[nodiscard]] std::string_view                  componentId() const noexcept;
        [[nodiscard]] std::string_view                  propertyId() const noexcept;
        [[nodiscard]] schema::PropertySchema const     &property() const noexcept;
        [[nodiscard]] EditorPropertyPresentation const &presentation() const noexcept;

        [[nodiscard]] schema::SchemaOperationOutcome read(schema::PropertyValue &out_value) const;
        [[nodiscard]] PropertyEditPayload            makeEditPayload(schema::PropertyValue value) const;

      private:
        schema::SchemaRegistry const      *registry_         = nullptr;
        scene::ScenePropertyAccessContext *access_           = nullptr;
        schema::ComponentSchema const     *component_schema_ = nullptr;
        schema::PropertySchema const      *property_         = nullptr;
        EditorPropertyPresentation const  *presentation_     = nullptr;
        schema::AccessStatus               status_;
    };

} // namespace delta::grfx::editor::imgui

#endif // DELTA_GRFX_EDITOR_IMGUI_INSPECTORS_PROPERTY_HANDLE_HPP
