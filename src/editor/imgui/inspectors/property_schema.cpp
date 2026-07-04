#include "editor/imgui/inspectors/property_schema.hpp"

#include "editor/imgui/drag_drop/asset_drag_payload.hpp"

#include <array>
#include <optional>
#include <span>
#include <string_view>

#include "schema/property.hpp"

namespace delta::grfx::editor::imgui {
    namespace {

        [[nodiscard]] constexpr EditorPropertyPresentation presentation(
            std::string_view                  id,
            EditorPropertyCommitMode          commit_mode,
            EditorFloatDisplayMode            float_display_mode = EditorFloatDisplayMode::Raw,
            float                             drag_speed         = 0.05F,
            float                             minimum            = 0.0F,
            float                             maximum            = 0.0F,
            std::optional<EditorAssetRefDesc> asset_ref          = std::nullopt
        ) noexcept {
            return EditorPropertyPresentation{
                .id                 = id,
                .commit_mode        = commit_mode,
                .float_display_mode = float_display_mode,
                .drag_speed         = drag_speed,
                .minimum            = minimum,
                .maximum            = maximum,
                .asset_ref          = asset_ref,
            };
        }

        constexpr EditorAssetRefDesc kTextureAssetRef{
            .accepted_payload_type = kAssetTextureUriPayloadType,
            .drop_label            = "Drop Texture Here",
            .empty_text            = "<empty texture URI>",
        };

        [[nodiscard]] constexpr EditorAssetRefDesc assetRefDesc(
            std::string_view accepted_payload_type,
            std::string_view drop_label,
            std::string_view empty_text
        ) noexcept {
            return EditorAssetRefDesc{
                .accepted_payload_type = accepted_payload_type,
                .drop_label            = drop_label,
                .empty_text            = empty_text,
            };
        }

        [[nodiscard]] std::optional<EditorAssetRefDesc> assetRefDescFor(
            schema::AssetConstraintDesc const &constraint
        ) noexcept {
            if (constraint.asset_type == "StaticMesh") {
                return assetRefDesc(kAssetStaticMeshUriPayloadType, "Drop OBJ Static Mesh Here", "<empty mesh URI>");
            }
            if (constraint.asset_type == "Model") {
                return assetRefDesc(kAssetModelUriPayloadType, "Drop GLB Model Here", "<empty model URI>");
            }
            if (constraint.asset_type == "Material") {
                return assetRefDesc(kAssetMaterialUriPayloadType, "Drop .material Here", "<empty material URI>");
            }
            if (constraint.asset_type == "Texture") {
                return kTextureAssetRef;
            }
            return std::nullopt;
        }

        [[nodiscard]] bool usesReadonlyPresentation(schema::PropertySchema const &property) noexcept {
            return property.edit_policy != schema::PropertyEditPolicy::ReadWrite ||
                   property.value_kind == schema::PropertyValueKind::Text ||
                   property.ui.control == schema::PropertyUiControl::TextValue;
        }

        [[nodiscard]] EditorPropertyCommitMode defaultCommitModeFor(
            schema::PropertySchema const &property
        ) noexcept {
            if (usesReadonlyPresentation(property)) {
                return EditorPropertyCommitMode::Readonly;
            }

            switch (property.value_kind) {
                case schema::PropertyValueKind::Bool:
                    return EditorPropertyCommitMode::Immediate;
                case schema::PropertyValueKind::Float:
                case schema::PropertyValueKind::Vec3:
                case schema::PropertyValueKind::Color3:
                    return EditorPropertyCommitMode::DragCommit;
                case schema::PropertyValueKind::String:
                    return EditorPropertyCommitMode::TextCommit;
                case schema::PropertyValueKind::Enum:
                    return EditorPropertyCommitMode::Immediate;
                case schema::PropertyValueKind::AssetRef:
                    return EditorPropertyCommitMode::DropCommit;
                case schema::PropertyValueKind::Int:
                case schema::PropertyValueKind::Text:
                    return EditorPropertyCommitMode::Readonly;
            }
            return EditorPropertyCommitMode::Readonly;
        }

        constexpr std::array<EditorPropertyPresentation, 32> kEditorPropertyPresentations{
            presentation("scene.identity.name", EditorPropertyCommitMode::DragCommit),
            presentation("scene.identity.stable_path", EditorPropertyCommitMode::DragCommit),
            presentation("scene.identity.guid", EditorPropertyCommitMode::Readonly),
            presentation("scene.transform.translation", EditorPropertyCommitMode::DragCommit),
            presentation("scene.transform.rotation_vector", EditorPropertyCommitMode::DragCommit, EditorFloatDisplayMode::Raw, 0.01F),
            presentation("scene.transform.scale", EditorPropertyCommitMode::DragCommit),
            presentation("scene.camera.projection.mode", EditorPropertyCommitMode::Immediate),
            presentation(
                "scene.camera.projection.fov_y",
                EditorPropertyCommitMode::DragCommit,
                EditorFloatDisplayMode::RadiansAsDegrees,
                0.25F,
                15.0F,
                120.0F
            ),
            presentation(
                "scene.camera.projection.orthographic_size",
                EditorPropertyCommitMode::DragCommit,
                EditorFloatDisplayMode::Raw,
                0.05F,
                0.01F,
                1000.0F
            ),
            presentation(
                "scene.camera.projection.near_plane",
                EditorPropertyCommitMode::DragCommit,
                EditorFloatDisplayMode::Raw,
                0.01F,
                0.001F,
                10.0F
            ),
            presentation(
                "scene.camera.projection.far_plane",
                EditorPropertyCommitMode::DragCommit,
                EditorFloatDisplayMode::Raw,
                1.0F,
                0.01F,
                10000.0F
            ),
            presentation("scene.camera.projection.aspect_ratio", EditorPropertyCommitMode::Readonly),
            presentation("scene.static_mesh.enabled", EditorPropertyCommitMode::Immediate),
            presentation(
                "scene.static_mesh.mesh",
                EditorPropertyCommitMode::DropCommit,
                EditorFloatDisplayMode::Raw,
                0.05F,
                0.0F,
                0.0F,
                EditorAssetRefDesc{
                    .accepted_payload_type = kAssetStaticMeshUriPayloadType,
                    .drop_label            = "Drop OBJ Static Mesh Here",
                    .empty_text            = "<empty mesh URI>",
                }
            ),
            presentation(
                "scene.static_mesh.material",
                EditorPropertyCommitMode::DropCommit,
                EditorFloatDisplayMode::Raw,
                0.05F,
                0.0F,
                0.0F,
                EditorAssetRefDesc{
                    .accepted_payload_type = kAssetMaterialUriPayloadType,
                    .drop_label            = "Drop .material Here",
                    .empty_text            = "<empty material URI>",
                }
            ),
            presentation("scene.model.enabled", EditorPropertyCommitMode::Immediate),
            presentation(
                "scene.model.model",
                EditorPropertyCommitMode::DropCommit,
                EditorFloatDisplayMode::Raw,
                0.05F,
                0.0F,
                0.0F,
                EditorAssetRefDesc{
                    .accepted_payload_type = kAssetModelUriPayloadType,
                    .drop_label            = "Drop GLB Model Here",
                    .empty_text            = "<empty model URI>",
                }
            ),
            presentation("scene.model.scene", EditorPropertyCommitMode::Readonly),
            presentation("scene.directional_light.enabled", EditorPropertyCommitMode::Immediate),
            presentation("scene.directional_light.color", EditorPropertyCommitMode::DragCommit),
            presentation("scene.directional_light.intensity", EditorPropertyCommitMode::DragCommit),
            presentation("scene.skybox.enabled", EditorPropertyCommitMode::Immediate),
            presentation("scene.skybox.right", EditorPropertyCommitMode::DropCommit, EditorFloatDisplayMode::Raw, 0.05F, 0.0F, 0.0F, kTextureAssetRef),
            presentation("scene.skybox.left", EditorPropertyCommitMode::DropCommit, EditorFloatDisplayMode::Raw, 0.05F, 0.0F, 0.0F, kTextureAssetRef),
            presentation("scene.skybox.top", EditorPropertyCommitMode::DropCommit, EditorFloatDisplayMode::Raw, 0.05F, 0.0F, 0.0F, kTextureAssetRef),
            presentation("scene.skybox.bottom", EditorPropertyCommitMode::DropCommit, EditorFloatDisplayMode::Raw, 0.05F, 0.0F, 0.0F, kTextureAssetRef),
            presentation("scene.skybox.front", EditorPropertyCommitMode::DropCommit, EditorFloatDisplayMode::Raw, 0.05F, 0.0F, 0.0F, kTextureAssetRef),
            presentation("scene.skybox.back", EditorPropertyCommitMode::DropCommit, EditorFloatDisplayMode::Raw, 0.05F, 0.0F, 0.0F, kTextureAssetRef),
            presentation("scene.skybox.sky_color", EditorPropertyCommitMode::DragCommit),
            presentation("scene.skybox.ground_color", EditorPropertyCommitMode::DragCommit),
            presentation("scene.skybox.diffuse_intensity", EditorPropertyCommitMode::DragCommit),
            presentation("scene.skybox.specular_intensity", EditorPropertyCommitMode::DragCommit),
        };

    } // namespace

    std::span<EditorPropertyPresentation const> editorPropertyPresentations() noexcept {
        return kEditorPropertyPresentations;
    }

    EditorPropertyPresentation const *editorPropertyPresentation(std::string_view id) noexcept {
        for (EditorPropertyPresentation const &presentation: kEditorPropertyPresentations) {
            if (presentation.id == id) {
                return &presentation;
            }
        }
        return nullptr;
    }

    EditorPropertyPresentation editorPropertyPresentationFor(schema::PropertySchema const &property) noexcept {
        if (EditorPropertyPresentation const *explicit_presentation = editorPropertyPresentation(property.id);
            explicit_presentation != nullptr) {
            return *explicit_presentation;
        }

        EditorPropertyPresentation presentation{
            .id                 = property.id,
            .commit_mode        = defaultCommitModeFor(property),
            .float_display_mode = EditorFloatDisplayMode::Raw,
            .drag_speed         = 0.05F,
            .minimum            = 0.0F,
            .maximum            = 0.0F,
            .asset_ref          = std::nullopt,
        };
        if (property.value_kind == schema::PropertyValueKind::AssetRef) {
            presentation.asset_ref = assetRefDescFor(property.asset_constraint);
        }
        return presentation;
    }

} // namespace delta::grfx::editor::imgui
